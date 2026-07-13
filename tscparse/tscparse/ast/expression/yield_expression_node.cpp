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

#include "yield_expression_node.hpp"

using namespace tscc::parse::ast;

yield_expression_node::yield_expression_node(
	tscc::lex::token yield_keyword, tscc::lex::token asterisk,
	std::unique_ptr<const expression_node> operand)
	: yield_(std::move(yield_keyword)),
	  asterisk_(std::move(asterisk)),
	  operand_(std::move(operand)) {}

meta_property_node::meta_property_node(tscc::lex::token keyword,
									   tscc::lex::token dot,
									   tscc::lex::token name)
	: keyword_(std::move(keyword)),
	  dot_(std::move(dot)),
	  name_(std::move(name)) {}

import_call_expression_node::import_call_expression_node(
	tscc::lex::token import_keyword, tscc::lex::token open_paren,
	std::vector<std::unique_ptr<const expression_node>> arguments,
	tscc::lex::token close_paren)
	: import_(std::move(import_keyword)),
	  open_paren_(std::move(open_paren)),
	  arguments_(std::move(arguments)),
	  close_paren_(std::move(close_paren)) {}
