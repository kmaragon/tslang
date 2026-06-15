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

#include "property_signature_node.hpp"

using namespace tscc::parse::ast;

const tscc::lex::token* property_signature_node::readonly_keyword()
	const noexcept {
	return readonly_ ? &readonly_ : nullptr;
}

const tscc::lex::token& property_signature_node::name() const noexcept {
	return name_;
}

const tscc::lex::token* property_signature_node::question_mark()
	const noexcept {
	return question_ ? &question_ : nullptr;
}

bool property_signature_node::is_computed_name() const noexcept {
	return static_cast<bool>(computed_open_bracket_);
}

const qualified_name& property_signature_node::computed_name()
	const noexcept {
	return computed_name_;
}

const type_definition* property_signature_node::type() const noexcept {
	return type_.get();
}
