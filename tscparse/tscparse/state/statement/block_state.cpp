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

#include "block_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "statement_visitor.hpp"

using namespace tscc::parse::state;

block_state::block_state(lex::token open_brace, ast::statement_context ctx)
	: node_(std::make_unique<ast::block_statement_node>(std::move(open_brace))),
	  ctx_(ctx) {
	// A block is by definition not a single-statement position.
	ctx_.single_statement = false;
}

state_result block_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	return token.visit(
		statement_visitor{this, token.location(), token, ctx_});
}

accept_result block_state::accept_child(std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));
	node_->statements_.emplace_back(std::move(child));
	return accept_result::stay();
}

statement_body_state::statement_body_state(ast::statement_context ctx)
	: ctx_(ctx) {
	ctx_.single_statement = true;
}

state_result statement_body_state::process(parser& /*p*/,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	return token.visit(
		statement_visitor{this, token.location(), token, ctx_});
}

accept_result statement_body_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

empty_statement_state::empty_statement_state(lex::token semicolon)
	: semicolon_(std::move(semicolon)) {}

state_result empty_statement_state::process(parser& /*p*/,
											const lex::token& /*token*/) {
	return state_result::complete(std::make_unique<ast::empty_statement_node>(
									  std::move(semicolon_)))
		.reprocess();
}

accept_result empty_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

std::optional<state_result> empty_statement_state::on_eof() {
	return state_result::complete(
		std::make_unique<ast::empty_statement_node>(std::move(semicolon_)));
}

debugger_statement_state::debugger_statement_state(lex::token debugger_keyword)
	: debugger_(std::move(debugger_keyword)) {}

state_result debugger_statement_state::process(parser& p,
											   const lex::token& token) {
	if (token.is<lex::tokens::semicolon_token>()) {
		return state_result::complete(
			std::make_unique<ast::debugger_statement_node>(std::move(debugger_),
														   token));
	}
	if (token.is<lex::tokens::newline_token>() ||
		token.is<lex::tokens::close_brace_token>()) {
		return state_result::complete(
				   std::make_unique<ast::debugger_statement_node>(
					   std::move(debugger_), lex::token{}))
			.reprocess();
	}
	throw expected_token(token.location(), "';'", token->to_string());
}

accept_result debugger_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

std::optional<state_result> debugger_statement_state::on_eof() {
	return state_result::complete(
		std::make_unique<ast::debugger_statement_node>(std::move(debugger_),
													   lex::token{}));
}
