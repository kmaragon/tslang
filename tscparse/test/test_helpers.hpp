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

#pragma once

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <sstream>
#include <tscfakes/fake_source.hpp>
#include <tsclex/lexer.hpp>
#include <tscparse/ast/source_file_node.hpp>
#include <tscparse/parser.hpp>

namespace test_utils {

/**
 * \brief Holds all parsing artifacts to keep them alive during testing
 *
 * Members are heap-allocated so that moving the struct does not
 * invalidate the references the lexer/parser hold into the stream.
 */
struct parse_result {
	std::unique_ptr<std::stringstream> stream;
	std::shared_ptr<fake_source> source;
	std::unique_ptr<tscc::lex::lexer> lexer;
	std::unique_ptr<tscc::parse::parser> parser;
	std::unique_ptr<tscc::parse::ast::source_file_node> root;
};

/**
 * \brief Parse a source string and return the full AST
 */
inline parse_result parse_source(const std::string& input) {
	parse_result r;
	r.stream = std::make_unique<std::stringstream>(input);
	r.source = std::make_shared<fake_source>("test.ts");
	r.lexer = std::make_unique<tscc::lex::lexer>(*r.stream, r.source);
	r.parser = std::make_unique<tscc::parse::parser>(*r.lexer);
	r.root = r.parser->parse();
	return r;
}

/**
 * \brief Parse a source string under the .tsx flavor (JSX enabled)
 */
inline parse_result parse_tsx_source(const std::string& input) {
	parse_result r;
	r.stream = std::make_unique<std::stringstream>(input);
	r.source = std::make_shared<fake_source>("test.tsx");
	r.source->language_variant(tscc::lex::ts_language_variant::tsx);
	r.lexer = std::make_unique<tscc::lex::lexer>(*r.stream, r.source);
	r.parser = std::make_unique<tscc::parse::parser>(*r.lexer);
	r.root = r.parser->parse();
	return r;
}

/**
 * \brief Parse .tsx and return the first child cast to a node type
 */
template <typename Node>
const Node& parse_tsx_node(const std::string& input) {
	static std::vector<parse_result> results;
	results.emplace_back(parse_tsx_source(input));
	auto& r = results.back();
	REQUIRE(r.root != nullptr);
	REQUIRE_FALSE(r.root->children().empty());
	auto* typed = dynamic_cast<const Node*>(r.root->children().front().get());
	REQUIRE(typed != nullptr);
	return *typed;
}

/**
 * \brief Parse and return the first child node cast to a specific type
 *
 * Fails the test if the result has no children or the first child
 * is not the expected node type. Results are kept alive in a static
 * vector for the lifetime of the test run.
 */
template <typename Node>
const Node& parse_node(const std::string& input) {
	static std::vector<parse_result> results;
	results.emplace_back(parse_source(input));
	auto& r = results.back();
	REQUIRE(r.root != nullptr);
	REQUIRE_FALSE(r.root->children().empty());
	auto* typed = dynamic_cast<const Node*>(r.root->children().front().get());
	REQUIRE(typed != nullptr);
	REQUIRE(typed->parent() == r.root.get());
	return *typed;
}

}  // namespace test_utils
