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

#include "literal_expression_node.hpp"
#include <tsclex/tokens/regex_token.hpp>

using namespace tscc::parse::ast;

literal_expression_node::literal_expression_node(tscc::lex::token literal)
	: literal_(std::move(literal)) {}

expression_node::kind literal_expression_node::expression_kind()
	const noexcept {
	return literal_.is<lex::tokens::regex_token>() ? kind::regex
												   : kind::literal;
}
