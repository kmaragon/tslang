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

#include "infer_type_node.hpp"

using namespace tscc::parse::ast;

infer_type_node::infer_type_node(lex::token infer_keyword)
	: infer_keyword_(std::move(infer_keyword)) {}

const tscc::lex::token& infer_type_node::infer_keyword() const noexcept {
	return infer_keyword_;
}

lexeme<std::string_view> infer_type_node::name() const {
	return {&name_};
}

const type_definition* infer_type_node::constraint() const noexcept {
	return constraint_.get();
}
