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

#include "conditional_type_node.hpp"

using namespace tscc::parse::ast;

conditional_type_node::conditional_type_node() = default;

const type_definition& conditional_type_node::check_type() const noexcept {
	return *check_;
}

const tscc::lex::token& conditional_type_node::extends_keyword()
	const noexcept {
	return extends_keyword_;
}

const type_definition& conditional_type_node::extends_type() const noexcept {
	return *extends_type_;
}

const type_definition& conditional_type_node::true_type() const noexcept {
	return *true_type_;
}

const type_definition& conditional_type_node::false_type() const noexcept {
	return *false_type_;
}
