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

#include "function_state.hpp"
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../ast/statement/statement_context.hpp"
#include "../error/ambient_context_errors.hpp"
#include "../error/expected_token.hpp"
#include "../error/identifier_expected.hpp"
#include "state_result.hpp"
#include "statement/block_state.hpp"
#include "token_helpers.hpp"
#include "type/parameter_list_state.hpp"
#include "type/return_type_state.hpp"
#include "type/type_parameter_list_state.hpp"

using namespace tscc::parse::state;

function_state::function_state(lex::token function_keyword,
							   bool allow_anonymous, bool ambient)
	: node_(std::make_unique<ast::function_node>(std::move(function_keyword))),
	  allow_anonymous_(allow_anonymous),
	  ambient_(ambient) {}

function_state::function_state(lex::token async_keyword,
							   lex::token function_keyword,
							   bool allow_anonymous)
	: node_(std::make_unique<ast::function_node>(std::move(function_keyword))),
	  allow_anonymous_(allow_anonymous) {
	node_->async_ = std::move(async_keyword);
}

state_result function_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!name_done_) {
		if (token.is<lex::tokens::asterisk_token>() && !node_->asterisk_) {
			node_->asterisk_ = token;
			return state_result::stay();
		}
		if (detail::can_be_identifier(token)) {
			lex::token name = token;
			detail::normalize_identifier(name);
			node_->name_ = std::move(name);
			name_done_ = true;
			return state_result::stay();
		}
		if (allow_anonymous_ && (token.is<lex::tokens::open_paren_token>() ||
								 token.is<lex::tokens::less_token>())) {
			name_done_ = true;
			return state_result::stay().reprocess();
		}
		throw identifier_expected(token.location());
	}

	if (!params_started_) {
		if (token.is<lex::tokens::less_token>() && !type_params_done_) {
			node_->less_than_ = token;
			type_params_done_ = true;
			return state_result::push<type_parameter_list_state>(
				&node_->type_parameters_, &node_->greater_than_);
		}
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			params_started_ = true;
			return state_result::push<parameter_list_state>(
				&node_->parameters_, &node_->close_paren_,
				ast::type_context{}, /*allow_initializers=*/true);
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (params_done_ && !return_pushed_ && !body_pushed_) {
		if (token.is<lex::tokens::colon_token>()) {
			node_->colon_ = token;
			return_pushed_ = true;
			return state_result::push<return_type_state>(ast::type_context{});
		}
	}

	if (params_done_ && !body_pushed_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			if (ambient_) {
				throw implementation_in_ambient_context(token.location());
			}
			body_pushed_ = true;
			ast::statement_context body_ctx;
			body_ctx.allow_return = true;
			return state_result::push<block_state>(token, body_ctx);
		}
		// No body — an overload signature or ambient declaration.
		// Implementation adjacency (TS2391) is a later-pass concern.
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::newline_token>() ||
			token.is<lex::tokens::close_brace_token>()) {
			return state_result::complete(std::move(node_)).reprocess();
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	throw expected_token(token.location(), "'('", token->to_string());
}

accept_result function_state::accept_child(std::unique_ptr<ast::ast_node> child) {
	if (body_pushed_) {
		node_->body_ = std::unique_ptr<const ast::block_statement_node>(
			static_cast<const ast::block_statement_node*>(child.release()));
		return accept_result::complete(std::move(node_));
	}
	if (return_pushed_ && !return_done_) {
		child = node_->adopt_child(std::move(child));
		node_->return_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return_done_ = true;
		return accept_result::stay();
	}
	// type_parameter_list_state and parameter_list_state complete with
	// nullptr after writing through the pointers.
	if (params_started_ && !params_done_) {
		params_done_ = true;
	}
	return accept_result::stay();
}

std::optional<state_result> function_state::on_eof() {
	if (params_done_ && !body_pushed_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
