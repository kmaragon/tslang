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

#include "try_statement_state.hpp"
#include <tsclex/tokens/catch_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/finally_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../error/catch_or_finally_expected.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/identifier_expected.hpp"
#include "../binding_pattern_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "../type/type_expression_state.hpp"
#include "block_state.hpp"

using namespace tscc::parse::state;

try_statement_state::try_statement_state(lex::token try_keyword,
										 ast::statement_context ctx)
	: node_(std::make_unique<ast::try_statement_node>(std::move(try_keyword))),
	  ctx_(ctx) {}

state_result try_statement_state::process(parser& /*p*/,
										  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!try_done_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			return state_result::push<block_state>(token, ctx_);
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	if (in_catch_head_) {
		if (!catch_binding_done_) {
			if (token.is<lex::tokens::open_brace_token>() ||
				token.is<lex::tokens::open_bracket_token>()) {
				catch_binding_done_ = true;
				expecting_catch_pattern_ = true;
				return state_result::push<binding_pattern_state>(token);
			}
			if (detail::can_be_identifier(token)) {
				lex::token name = token;
				detail::normalize_identifier(name);
				node_->catch_binding_ = std::move(name);
				catch_binding_done_ = true;
				return state_result::stay();
			}
			throw identifier_expected(token.location());
		}
		if (token.is<lex::tokens::colon_token>() && !node_->catch_colon_) {
			node_->catch_colon_ = token;
			expecting_catch_type_ = true;
			return state_result::push<type_expression_state>(
				ast::type_context{});
		}
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->catch_close_paren_ = token;
			in_catch_head_ = false;
			catch_pending_block_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	if (catch_pending_block_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			return state_result::push<block_state>(token, ctx_);
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	if (finally_pending_block_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			return state_result::push<block_state>(token, ctx_);
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	if (!catch_done_ && token.is<lex::tokens::catch_token>()) {
		node_->catch_ = token;
		catch_done_ = true;
		return state_result::stay();
	}
	if (catch_done_ && !node_->catch_block_) {
		// After `catch`: either a parenthesized binding or the block.
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->catch_open_paren_ = token;
			in_catch_head_ = true;
			return state_result::stay();
		}
		catch_pending_block_ = true;
		return state_result::stay().reprocess();
	}

	if (token.is<lex::tokens::finally_token>()) {
		node_->finally_ = token;
		finally_pending_block_ = true;
		return state_result::stay();
	}

	if (!node_->catch_block_ && !node_->finally_block_) {
		throw catch_or_finally_expected(token.location());
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result try_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (expecting_catch_pattern_) {
		child = node_->adopt_child(std::move(child));
		node_->catch_pattern_ = std::unique_ptr<const ast::binding_pattern>(
			static_cast<const ast::binding_pattern*>(child.release()));
		expecting_catch_pattern_ = false;
		return accept_result::stay();
	}
	if (expecting_catch_type_) {
		child = node_->adopt_child(std::move(child));
		node_->catch_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		expecting_catch_type_ = false;
		return accept_result::stay();
	}

	auto block = std::unique_ptr<const ast::block_statement_node>(
		static_cast<const ast::block_statement_node*>(child.release()));
	if (!try_done_) {
		node_->try_block_ = std::move(block);
		try_done_ = true;
		return accept_result::stay();
	}
	if (catch_pending_block_) {
		node_->catch_block_ = std::move(block);
		catch_pending_block_ = false;
		return accept_result::stay();
	}
	node_->finally_block_ = std::move(block);
	finally_pending_block_ = false;
	return accept_result::complete(std::move(node_));
}

std::optional<state_result> try_statement_state::on_eof() {
	if (try_done_ && !in_catch_head_ && !catch_pending_block_ &&
		!finally_pending_block_ &&
		(node_->catch_block_ || node_->finally_block_)) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
