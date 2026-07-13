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

#include "jump_statement_states.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/statement/expression_statement_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/expression_expected.hpp"
#include "../../parser.hpp"
#include "../expression/expression_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "block_state.hpp"
#include "expression_statement_state.hpp"

using namespace tscc::parse::state;

throw_statement_state::throw_statement_state(lex::token throw_keyword)
	: node_(std::make_unique<ast::throw_statement_node>(
		  std::move(throw_keyword))) {}

state_result throw_statement_state::process(parser& /*p*/,
											const lex::token& token) {
	if (!expression_done_ && !node_->expression_) {
		if (token.is<lex::tokens::newline_token>() ||
			token.is<lex::tokens::semicolon_token>()) {
			// No ASI relief: `throw;` is never legal.
			throw expression_expected(token.location());
		}
		return state_result::push<expression_state>().reprocess();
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

accept_result throw_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	node_->expression_ = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	expression_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> throw_statement_state::on_eof() {
	if (expression_done_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

return_statement_state::return_statement_state(lex::token return_keyword)
	: node_(std::make_unique<ast::return_statement_node>(
		  std::move(return_keyword))) {}

state_result return_statement_state::process(parser& /*p*/,
											 const lex::token& token) {
	if (!expression_pushed_ && !expression_done_) {
		if (token.is<lex::tokens::newline_token>()) {
			// ASI: `return\nexpr` returns undefined.
			return state_result::complete(std::move(node_)).reprocess();
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::close_brace_token>()) {
			return state_result::complete(std::move(node_)).reprocess();
		}
		expression_pushed_ = true;
		return state_result::push<expression_state>().reprocess();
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

accept_result return_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	node_->expression_ = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	expression_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> return_statement_state::on_eof() {
	if (!expression_pushed_ || expression_done_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

break_continue_statement_state::break_continue_statement_state(
	lex::token keyword, bool is_break)
	: node_(std::make_unique<ast::break_continue_statement_node>(
		  std::move(keyword), is_break)) {}

state_result break_continue_statement_state::process(parser& p,
													 const lex::token& token) {
	if (token.is<lex::tokens::semicolon_token>()) {
		node_->semicolon_ = token;
		return state_result::complete(std::move(node_));
	}
	if (token.is<lex::tokens::newline_token>() ||
		token.is<lex::tokens::close_brace_token>()) {
		return state_result::complete(std::move(node_)).reprocess();
	}
	if (!node_->label_ && detail::can_be_identifier(token) &&
		!p.newline_before_current()) {
		lex::token label = token;
		detail::normalize_identifier(label);
		node_->label_ = std::move(label);
		return state_result::stay();
	}
	throw expected_token(token.location(), "';'", token->to_string());
}

accept_result break_continue_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

std::optional<state_result> break_continue_statement_state::on_eof() {
	return state_result::complete(std::move(node_));
}

labeled_or_expression_state::labeled_or_expression_state(
	lex::token identifier, ast::statement_context ctx)
	: identifier_(std::move(identifier)), ctx_(ctx) {}

state_result labeled_or_expression_state::process(parser& /*p*/,
												  const lex::token& token) {
	if (node_) {
		// The labeled statement follows the `:`; jump targeting flows
		// through unchanged (`outer: for (;;) break outer;`).
		return state_result::push<statement_body_state>(ctx_).reprocess();
	}

	if (token.is<lex::tokens::colon_token>()) {
		node_ = std::make_unique<ast::labeled_statement_node>(
			std::move(identifier_), token);
		return state_result::stay();
	}

	// Not a label: the identifier begins an expression statement.
	lex::token name = std::move(identifier_);
	detail::normalize_identifier(name);
	return state_result::push<expression_statement_state>(
			   std::make_unique<ast::identifier_expression_node>(
				   std::move(name)))
		.reprocess();
}

accept_result labeled_or_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (node_) {
		node_->statement_ = std::unique_ptr<const ast::statement_node>(
			static_cast<const ast::statement_node*>(child.release()));
		return accept_result::complete(std::move(node_));
	}
	return accept_result::complete(std::move(child));
}

std::optional<state_result> labeled_or_expression_state::on_eof() {
	if (!node_ && identifier_) {
		return state_result::complete(
			std::make_unique<ast::expression_statement_node>(
				std::make_unique<ast::identifier_expression_node>(
					std::move(identifier_)),
				lex::token{}));
	}
	return std::nullopt;
}
