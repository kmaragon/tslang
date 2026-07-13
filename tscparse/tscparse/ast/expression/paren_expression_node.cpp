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

#include "paren_expression_node.hpp"

using namespace tscc::parse::ast;

paren_expression_node::paren_expression_node(
	tscc::lex::token open_paren,
	std::unique_ptr<const expression_node> expression,
	tscc::lex::token close_paren)
	: open_paren_(std::move(open_paren)),
	  expression_(std::move(expression)),
	  close_paren_(std::move(close_paren)) {}
