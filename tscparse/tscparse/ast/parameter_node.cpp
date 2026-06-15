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

#include "parameter_node.hpp"
#include <tsclex/tokens/this_token.hpp>

using namespace tscc::parse::ast;

parameter_node::parameter_node() = default;

bool parameter_node::is_rest() const noexcept {
	return static_cast<bool>(ellipsis_);
}

bool parameter_node::is_optional() const noexcept {
	return static_cast<bool>(question_);
}

bool parameter_node::is_this() const noexcept {
	return name_ && name_.is<lex::tokens::this_token>();
}

lexeme<std::string_view> parameter_node::name() const {
	return {&name_};
}

const type_definition* parameter_node::type() const noexcept {
	return type_.get();
}
