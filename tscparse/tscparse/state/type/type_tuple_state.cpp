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

#include "type_tuple_state.hpp"
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "tuple_element_states.hpp"

using namespace tscc::parse::state;

type_tuple_state::type_tuple_state(lex::token open_bracket,
								   ast::type_context ctx)
	: node_(std::make_unique<ast::tuple_type_node>(std::move(open_bracket))),
	  ctx_(ctx) {}

state_result type_tuple_state::process(parser& /*p*/,
									   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::close_bracket_token>()) {
		node_->close_bracket_ = token;
		return state_result::complete(std::move(node_));
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (!need_separator_) {
			throw expected_token(token.location(), "tuple element",
								 token->to_string());
		}
		need_separator_ = false;
		return state_result::stay();
	}

	if (need_separator_) {
		throw expected_token(token.location(), "',' or ']'",
							 token->to_string());
	}

	return state_result::push<tuple_element_state>(ctx_).reprocess();
}

accept_result type_tuple_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto element = std::unique_ptr<const ast::tuple_element_node>(
		static_cast<const ast::tuple_element_node*>(child.release()));
	node_->elements_.emplace_back(std::move(element));
	need_separator_ = true;
	return accept_result::stay();
}
