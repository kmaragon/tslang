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

#include "interface_node.hpp"

using namespace tscc::parse::ast;

interface_node::interface_node(lex::token interface_keyword)
	: interface_keyword_(std::move(interface_keyword)) {}

const tscc::lex::token* interface_node::declare_keyword() const noexcept {
	return declare_keyword_ ? &declare_keyword_ : nullptr;
}

const tscc::lex::token* interface_node::keyword() const noexcept {
	return &interface_keyword_;
}

lexeme<std::string_view> interface_node::name() const {
	return {&name_};
}

const std::vector<std::unique_ptr<const type_parameter_node>>&
interface_node::type_parameters() const noexcept {
	return type_parameters_;
}

const tscc::lex::token* interface_node::extends_keyword() const noexcept {
	return extends_keyword_ ? &extends_keyword_ : nullptr;
}

const std::vector<std::unique_ptr<const type_reference_node>>&
interface_node::heritage() const noexcept {
	return heritage_;
}

const object_type_node& interface_node::body() const noexcept {
	return *body_;
}

bool interface_node::ambient() const noexcept {
	return static_cast<bool>(declare_keyword_);
}
