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

#include "index_signature_node.hpp"

using namespace tscc::parse::ast;

const tscc::lex::token* index_signature_node::readonly_keyword()
	const noexcept {
	return readonly_ ? &readonly_ : nullptr;
}

const tscc::lex::token& index_signature_node::key_name() const noexcept {
	return key_name_;
}

const type_definition& index_signature_node::key_type() const noexcept {
	return *key_type_;
}

const type_definition& index_signature_node::value_type() const noexcept {
	return *value_type_;
}
