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

#include "statement_placement_errors.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

with_statements_not_allowed::with_statements_not_allowed(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* with_statements_not_allowed::what() const noexcept {
	return "'with' statements are not allowed in strict mode.";
}

error_code with_statements_not_allowed::code() const noexcept {
	return error_code::ts1101;
}

declaration_only_inside_block::declaration_only_inside_block(
	const lex::source_location& location, std::string_view keyword) noexcept
	: parse_error(location), keyword_(keyword) {}

const char* declaration_only_inside_block::what() const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"'{}' declarations can only be declared inside a block.",
			keyword_);
	}
	return message_.c_str();
}

error_code declaration_only_inside_block::code() const noexcept {
	return error_code::ts1156;
}
