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

#include "tuple_type_node.hpp"

using namespace tscc::parse::ast;

tuple_type_node::tuple_type_node(tscc::lex::token open_bracket)
	: open_bracket_(std::move(open_bracket)) {}

const std::vector<std::unique_ptr<const tuple_element_node>>&
tuple_type_node::elements() const noexcept {
	return elements_;
}
