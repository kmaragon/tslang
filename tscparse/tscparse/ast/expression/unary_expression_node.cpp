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

#include "unary_expression_node.hpp"

using namespace tscc::parse::ast;

unary_expression_node::unary_expression_node(
	tscc::lex::token op, std::unique_ptr<const expression_node> operand)
	: op_(std::move(op)), operand_(std::move(operand)) {}

update_expression_node::update_expression_node(
	tscc::lex::token op, std::unique_ptr<const expression_node> operand,
	bool prefix)
	: op_(std::move(op)), operand_(std::move(operand)), prefix_(prefix) {}
