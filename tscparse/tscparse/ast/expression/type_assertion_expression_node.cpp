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

#include "type_assertion_expression_node.hpp"

using namespace tscc::parse::ast;

type_assertion_expression_node::type_assertion_expression_node(
	std::unique_ptr<const expression_node> expression, tscc::lex::token keyword,
	std::unique_ptr<const type_definition> type)
	: expression_(std::move(expression)),
	  keyword_(std::move(keyword)),
	  type_(std::move(type)) {}

type_assertion_expression_node::type_assertion_expression_node(
	std::unique_ptr<const expression_node> expression, tscc::lex::token keyword,
	tscc::lex::token const_keyword)
	: expression_(std::move(expression)),
	  keyword_(std::move(keyword)),
	  const_(std::move(const_keyword)) {}

type_assertion_expression_node::type_assertion_expression_node(
	lex::token less_than, std::unique_ptr<const type_definition> type,
	lex::token greater_than, std::unique_ptr<const expression_node> expression)
	: expression_(std::move(expression)),
	  type_(std::move(type)),
	  angle_less_(std::move(less_than)),
	  angle_greater_(std::move(greater_than)) {}
