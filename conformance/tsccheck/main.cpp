/*
 * TSCC - a Typescript Compiler
 * Copyright (c) 2026. Keef Aragon
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of  MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <tsclex/error.hpp>
#include <tsclex/lexer.hpp>
#include <tscparse/error.hpp>
#include <tscparse/parser.hpp>

namespace {

/// A file-backed source; the language variant derives from the
/// extension through the base class (.tsx/.jsx pick the JSX flavor).
class file_source final : public tscc::lex::source {
public:
	explicit file_source(std::string name) : name_(std::move(name)) {}

	std::string_view name() const override { return name_; }

private:
	std::string name_;
};

void print_escaped(const std::string_view text) {
	for (char c : text) {
		switch (c) {
			case '"': std::fputs("\\\"", stdout); break;
			case '\\': std::fputs("\\\\", stdout); break;
			case '\n': std::fputs("\\n", stdout); break;
			case '\t': std::fputs("\\t", stdout); break;
			default:
				if (static_cast<unsigned char>(c) < 0x20) {
					std::printf("\\u%04x", c);
				} else {
					std::fputc(c, stdout);
				}
		}
	}
}

/// One NDJSON record per file: the harness on the other side pairs it
/// with the official compiler's diagnostics.
int check(const char* path) {
	std::ifstream stream(path);
	if (!stream) {
		std::printf(R"({"file":"%s","status":"unreadable"})"
					"\n",
					path);
		return 1;
	}

	auto source = std::make_shared<file_source>(path);
	try {
		tscc::lex::lexer lexer(stream, source);
		tscc::parse::parser parser(lexer);
		auto root = parser.parse();
		std::printf(R"({"file":"%s","status":"ok"})"
					"\n",
					path);
		return 0;
	} catch (const tscc::parse::parse_error& e) {
		std::printf(
			R"({"file":"%s","status":"error","code":%u,"line":%zu,"column":%zu,"message":")",
			path, static_cast<unsigned>(e.code()), e.location().line(),
			e.location().column());
		print_escaped(e.what());
		std::fputs("\"}\n", stdout);
	} catch (const tscc::lex::lex_error& e) {
		std::printf(
			R"({"file":"%s","status":"error","code":%u,"line":%zu,"column":%zu,"message":")",
			path, static_cast<unsigned>(e.code()), e.location().line(),
			e.location().column());
		print_escaped(e.what());
		std::fputs("\"}\n", stdout);
	} catch (const std::exception& e) {
		// A crash is a harness-visible failure, never a silent skip.
		std::printf(R"({"file":"%s","status":"crash","message":")", path);
		print_escaped(e.what());
		std::fputs("\"}\n", stdout);
	}
	return 0;
}

}  // namespace

int main(int argc, char** argv) {
	int rc = 0;
	for (int i = 1; i < argc; ++i) {
		rc |= check(argv[i]);
	}
	return rc;
}
