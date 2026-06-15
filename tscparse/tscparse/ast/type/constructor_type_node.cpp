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

#include "constructor_type_node.hpp"

using namespace tscc::parse::ast;

constructor_type_node::constructor_type_node() = default;

bool constructor_type_node::is_abstract() const noexcept {
	return static_cast<bool>(abstract_);
}

const tscc::lex::token* constructor_type_node::abstract_keyword()
	const noexcept {
	return abstract_ ? &abstract_ : nullptr;
}

const tscc::lex::token& constructor_type_node::new_keyword() const noexcept {
	return new_;
}

const std::vector<std::unique_ptr<const type_parameter_node>>&
constructor_type_node::type_parameters() const noexcept {
	return type_parameters_;
}

const std::vector<std::unique_ptr<const parameter_node>>&
constructor_type_node::parameters() const noexcept {
	return parameters_;
}

const tscc::lex::token& constructor_type_node::arrow() const noexcept {
	return arrow_;
}

const type_definition& constructor_type_node::return_type() const noexcept {
	return *return_type_;
}
