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

#include "type_query_node.hpp"

using namespace tscc::parse::ast;

type_query_node::type_query_node(lex::token typeof_keyword)
	: typeof_keyword_(std::move(typeof_keyword)) {}

const tscc::lex::token& type_query_node::typeof_keyword() const noexcept {
	return typeof_keyword_;
}

const qualified_name& type_query_node::expr_name() const noexcept {
	return expr_name_;
}

const std::vector<std::unique_ptr<const type_definition>>&
type_query_node::type_arguments() const noexcept {
	return type_arguments_;
}
