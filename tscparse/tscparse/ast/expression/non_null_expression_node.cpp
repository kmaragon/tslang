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

#include "non_null_expression_node.hpp"

using namespace tscc::parse::ast;

non_null_expression_node::non_null_expression_node(
	std::unique_ptr<const expression_node> expression,
	tscc::lex::token exclamation)
	: expression_(std::move(expression)),
	  exclamation_(std::move(exclamation)) {}

spread_element_expression_node::spread_element_expression_node(
	tscc::lex::token ellipsis, std::unique_ptr<const expression_node> expression)
	: ellipsis_(std::move(ellipsis)), expression_(std::move(expression)) {}
