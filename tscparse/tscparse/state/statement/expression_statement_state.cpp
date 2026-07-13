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

#include "expression_statement_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../../ast/statement/expression_statement_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../expression/expression_state.hpp"
#include "../state_result.hpp"

using namespace tscc::parse::state;

expression_statement_state::expression_statement_state(
	std::unique_ptr<const ast::expression_node> seed)
	: node_seed_(std::move(seed)) {}

state_result expression_statement_state::process(parser& p,
												 const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<expression_state>(
					   std::move(node_seed_), ast::expression_context{})
				.reprocess();
		}
		return state_result::push<expression_state>().reprocess();
	}

	if (expression_done_) {
		if (token.is<lex::tokens::semicolon_token>()) {
			return state_result::complete(
				std::make_unique<ast::expression_statement_node>(
					std::move(expression_), token));
		}
		if (token.is<lex::tokens::newline_token>() ||
			token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			// ASI — the terminator belongs to the enclosing construct.
			// The line-break check covers the seeded paths (labels,
			// `let`), where the newline token was absorbed before the
			// ladder started.
			return state_result::complete(
					   std::make_unique<ast::expression_statement_node>(
						   std::move(expression_), lex::token{}))
				.reprocess();
		}
		throw expected_token(token.location(), "';'", token->to_string());
	}

	throw expected_token(token.location(), "expression", token->to_string());
}

accept_result expression_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	expression_ = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	expression_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> expression_statement_state::on_eof() {
	if (expression_done_) {
		return state_result::complete(
			std::make_unique<ast::expression_statement_node>(
				std::move(expression_), lex::token{}));
	}
	return std::nullopt;
}
