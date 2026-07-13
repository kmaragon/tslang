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

#include "conditional_expression_node.hpp"

using namespace tscc::parse::ast;

conditional_expression_node::conditional_expression_node(
	std::unique_ptr<const expression_node> condition, tscc::lex::token question,
	std::unique_ptr<const expression_node> when_true, tscc::lex::token colon,
	std::unique_ptr<const expression_node> when_false)
	: condition_(std::move(condition)),
	  question_(std::move(question)),
	  when_true_(std::move(when_true)),
	  colon_(std::move(colon)),
	  when_false_(std::move(when_false)) {}

assignment_expression_node::assignment_expression_node(
	std::unique_ptr<const expression_node> target, tscc::lex::token op,
	std::unique_ptr<const expression_node> value)
	: target_(std::move(target)),
	  op_(std::move(op)),
	  value_(std::move(value)) {}
