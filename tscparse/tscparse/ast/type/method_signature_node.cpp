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

#include "method_signature_node.hpp"

using namespace tscc::parse::ast;

method_signature_node::method_signature_node() = default;

const tscc::lex::token& method_signature_node::name() const noexcept {
	return name_;
}

bool method_signature_node::is_computed_name() const noexcept {
	return static_cast<bool>(computed_open_bracket_);
}

const qualified_name& method_signature_node::computed_name() const noexcept {
	return computed_name_;
}

bool method_signature_node::is_optional() const noexcept {
	return static_cast<bool>(question_);
}

const std::vector<std::unique_ptr<const type_parameter_node>>&
method_signature_node::type_parameters() const noexcept {
	return type_parameters_;
}

const std::vector<std::unique_ptr<const parameter_node>>&
method_signature_node::parameters() const noexcept {
	return parameters_;
}

const type_definition* method_signature_node::return_type() const noexcept {
	return return_type_.get();
}
