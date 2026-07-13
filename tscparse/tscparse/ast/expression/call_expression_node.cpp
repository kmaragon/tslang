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

#include "call_expression_node.hpp"

using namespace tscc::parse::ast;

call_expression_node::call_expression_node(
	std::unique_ptr<const expression_node> callee, tscc::lex::token question_dot,
	tscc::lex::token open_paren,
	std::vector<std::unique_ptr<const expression_node>> arguments,
	tscc::lex::token close_paren)
	: callee_(std::move(callee)),
	  question_dot_(std::move(question_dot)),
	  open_paren_(std::move(open_paren)),
	  arguments_(std::move(arguments)),
	  close_paren_(std::move(close_paren)) {}

new_expression_node::new_expression_node(
	tscc::lex::token new_keyword, std::unique_ptr<const expression_node> callee)
	: new_(std::move(new_keyword)), callee_(std::move(callee)) {}

new_expression_node::new_expression_node(
	tscc::lex::token new_keyword, std::unique_ptr<const expression_node> callee,
	tscc::lex::token open_paren,
	std::vector<std::unique_ptr<const expression_node>> arguments,
	tscc::lex::token close_paren)
	: new_(std::move(new_keyword)),
	  callee_(std::move(callee)),
	  open_paren_(std::move(open_paren)),
	  arguments_(std::move(arguments)),
	  close_paren_(std::move(close_paren)) {}

instantiation_expression_node::instantiation_expression_node(
	std::unique_ptr<const expression_node> expression, lex::token less_than,
	std::vector<std::unique_ptr<const type_definition>> type_arguments,
	lex::token greater_than)
	: expression_(std::move(expression)),
	  less_than_(std::move(less_than)),
	  type_arguments_(std::move(type_arguments)),
	  greater_than_(std::move(greater_than)) {}
