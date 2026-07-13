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

#include "type_predicate_node.hpp"
#include <tsclex/tokens/this_token.hpp>

using namespace tscc::parse::ast;

type_predicate_node::type_predicate_node() = default;

bool type_predicate_node::is_assertion() const noexcept {
	return static_cast<bool>(asserts_);
}

const tscc::lex::token* type_predicate_node::asserts_keyword()
	const noexcept {
	return asserts_ ? &asserts_ : nullptr;
}

const tscc::lex::token& type_predicate_node::parameter_name() const noexcept {
	return parameter_name_;
}

bool type_predicate_node::is_this() const noexcept {
	return parameter_name_ &&
		   parameter_name_.is<lex::tokens::this_token>();
}

const type_definition* type_predicate_node::type() const noexcept {
	return type_.get();
}
