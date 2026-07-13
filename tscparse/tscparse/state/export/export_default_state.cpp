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

#include "export_default_state.hpp"
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/namespace_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../error/identifier_expected.hpp"
#include "../../parser.hpp"
#include "../class_state.hpp"
#include "../expression/assignment_expression_state.hpp"
#include "../function_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"

using namespace tscc::parse::state;

export_default_state::export_default_state(lex::token export_keyword,
										   lex::token default_keyword)
	: node_(std::make_unique<ast::export_default_node>(
		  std::move(export_keyword), std::move(default_keyword))) {}

state_result export_default_state::process(parser& p,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!payload_pushed_) {
		payload_pushed_ = true;
		if (token.is<lex::tokens::function_token>()) {
			is_declaration_ = true;
			return state_result::push<function_state>(
				token, /*allow_anonymous=*/true);
		}
		if (token.is<lex::tokens::class_token>()) {
			is_declaration_ = true;
			return state_result::push<class_state>(token,
												   /*allow_anonymous=*/true);
		}
		// `async function`, async arrows, classes-in-expressions and
		// every other payload parse as an assignment expression; the
		// primary dispatch resolves the async forms.
		return state_result::push<assignment_expression_state>().reprocess();
	}

	if (payload_done_) {
		if (is_declaration_) {
			// Declarations end themselves; whatever follows is the
			// enclosing scope's business.
			return state_result::complete(std::move(node_)).reprocess();
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			return state_result::complete(std::move(node_)).reprocess();
		}
		throw expected_token(token.location(), "';'", token->to_string());
	}

	throw expected_token(token.location(), "expression", token->to_string());
}

accept_result export_default_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));
	if (is_declaration_) {
		node_->declaration_ = std::move(child);
	} else {
		node_->expression_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
	}
	payload_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> export_default_state::on_eof() {
	if (payload_done_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

export_as_namespace_state::export_as_namespace_state(lex::token export_keyword,
													 lex::token as_keyword)
	: node_(std::make_unique<ast::export_as_namespace_node>(
		  std::move(export_keyword), std::move(as_keyword))) {}

state_result export_as_namespace_state::process(parser& /*p*/,
												const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!namespace_done_) {
		if (token.is<lex::tokens::namespace_token>()) {
			node_->namespace_ = token;
			namespace_done_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'namespace'",
							 token->to_string());
	}

	if (!name_done_) {
		if (detail::can_be_identifier(token)) {
			lex::token name = token;
			detail::normalize_identifier(name);
			node_->name_ = std::move(name);
			name_done_ = true;
			return state_result::stay();
		}
		throw identifier_expected(token.location());
	}

	if (token.is<lex::tokens::semicolon_token>()) {
		node_->semicolon_ = token;
		return state_result::complete(std::move(node_));
	}
	if (token.is<lex::tokens::newline_token>() ||
		token.is<lex::tokens::close_brace_token>()) {
		return state_result::complete(std::move(node_)).reprocess();
	}
	throw expected_token(token.location(), "';'", token->to_string());
}

accept_result export_as_namespace_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

std::optional<state_result> export_as_namespace_state::on_eof() {
	if (name_done_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
