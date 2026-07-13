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

#include "member_access_expression_node.hpp"
#include <tsclex/tokens/question_dot_token.hpp>

using namespace tscc::parse::ast;

member_access_expression_node::member_access_expression_node(
	std::unique_ptr<const expression_node> object, tscc::lex::token accessor,
	tscc::lex::token name)
	: object_(std::move(object)),
	  accessor_(std::move(accessor)),
	  name_(std::move(name)) {}

bool member_access_expression_node::optional() const noexcept {
	return accessor_.is<lex::tokens::question_dot_token>();
}

element_access_expression_node::element_access_expression_node(
	std::unique_ptr<const expression_node> object, tscc::lex::token question_dot,
	tscc::lex::token open_bracket, std::unique_ptr<const expression_node> index,
	tscc::lex::token close_bracket)
	: object_(std::move(object)),
	  question_dot_(std::move(question_dot)),
	  open_bracket_(std::move(open_bracket)),
	  index_(std::move(index)),
	  close_bracket_(std::move(close_bracket)) {}
