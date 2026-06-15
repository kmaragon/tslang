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

#include "accessor_signature_node.hpp"
#include <tsclex/tokens/get_token.hpp>

using namespace tscc::parse::ast;

accessor_signature_node::accessor_signature_node() = default;

bool accessor_signature_node::is_getter() const noexcept {
	return accessor_keyword_.is<lex::tokens::get_token>();
}

const tscc::lex::token& accessor_signature_node::accessor_keyword()
	const noexcept {
	return accessor_keyword_;
}

const tscc::lex::token& accessor_signature_node::name() const noexcept {
	return name_;
}

const std::vector<std::unique_ptr<const parameter_node>>&
accessor_signature_node::parameters() const noexcept {
	return parameters_;
}

const type_definition* accessor_signature_node::return_type()
	const noexcept {
	return return_type_.get();
}
