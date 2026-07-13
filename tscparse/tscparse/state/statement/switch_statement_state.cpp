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

#include "switch_statement_state.hpp"
#include <tsclex/tokens/case_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../error/expected_token.hpp"
#include "../expression/expression_state.hpp"
#include "../state_result.hpp"
#include "statement_visitor.hpp"

using namespace tscc::parse::state;

switch_statement_state::switch_statement_state(lex::token switch_keyword,
											   ast::statement_context ctx)
	: node_(std::make_unique<ast::switch_statement_node>(
		  std::move(switch_keyword))),
	  ctx_(ctx) {}

state_result switch_statement_state::process(parser& /*p*/,
											 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!node_->open_paren_) {
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			return state_result::push<expression_state>();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (discriminant_done_ && !node_->close_paren_) {
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->close_paren_ = token;
			return state_result::stay();
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	if (!body_open_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			node_->open_brace_ = token;
			body_open_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	if (clause_test_pending_) {
		// The `:` after a case test / `default`.
		if (token.is<lex::tokens::colon_token>()) {
			node_->clauses_.back().colon = token;
			clause_test_pending_ = false;
			clause_open_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "':'", token->to_string());
	}

	if (token.is<lex::tokens::case_token>()) {
		auto& clause = node_->clauses_.emplace_back();
		clause.keyword = token;
		clause_test_pending_ = true;
		clause_open_ = false;
		return state_result::push<expression_state>();
	}
	if (token.is<lex::tokens::default_token>()) {
		auto& clause = node_->clauses_.emplace_back();
		clause.keyword = token;
		clause_test_pending_ = true;
		clause_open_ = false;
		return state_result::stay();
	}

	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	if (!clause_open_) {
		throw expected_token(token.location(), "'case' or 'default'",
							 token->to_string());
	}

	return token.visit(statement_visitor{this, token.location(), token,
										 ctx_.switch_body()});
}

accept_result switch_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!discriminant_done_ && !body_open_) {
		node_->discriminant_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		discriminant_done_ = true;
		return accept_result::stay();
	}
	auto& clause = node_->clauses_.back();
	if (clause_test_pending_ && !clause.test) {
		clause.test = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}
	child = node_->adopt_child(std::move(child));
	clause.statements.emplace_back(std::move(child));
	return accept_result::stay();
}
