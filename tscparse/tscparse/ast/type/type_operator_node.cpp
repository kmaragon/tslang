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

#include "type_operator_node.hpp"

using namespace tscc::parse::ast;

type_operator_node::type_operator_node(lex::token operator_token,
									   operator_kind op)
	: operator_token_(std::move(operator_token)), op_(op) {}

type_operator_node::operator_kind type_operator_node::op() const noexcept {
	return op_;
}

const tscc::lex::token& type_operator_node::operator_token() const noexcept {
	return operator_token_;
}

const type_definition& type_operator_node::operand() const noexcept {
	return *operand_;
}
