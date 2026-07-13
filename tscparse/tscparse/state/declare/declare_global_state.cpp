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

#include "declare_global_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include "../../error/expected_token.hpp"
#include "../module_scope_visitor.hpp"
#include "../state_result.hpp"

using namespace tscc::parse::state;

declare_global_state::declare_global_state(lex::token declare_keyword,
										   lex::token global_keyword)
	: node_(std::make_unique<ast::global_augmentation_node>(
		  std::move(declare_keyword), std::move(global_keyword))) {}

state_result declare_global_state::process(parser& /*p*/,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!body_open_) {
		if (!token.is<lex::tokens::open_brace_token>()) {
			throw expected_token(token.location(), "'{'", token->to_string());
		}
		node_->open_brace_ = token;
		body_open_ = true;
		return state_result::stay();
	}

	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	return token.visit(module_scope_visitor{this, token.location(), token,
										   /*ambient=*/true,
										   /*module_like=*/false});
}

accept_result declare_global_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		return accept_result::stay();
	}
	node_->children_.emplace_back(node_->adopt_child(std::move(child)));
	return accept_result::stay();
}
