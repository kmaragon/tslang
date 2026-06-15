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

#include "infer_type_state.hpp"
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

infer_type_state::infer_type_state(const lex::token& infer_keyword,
								   ast::type_context ctx)
	: ctx_(ctx),
	  node_(std::make_unique<ast::infer_type_node>(infer_keyword)) {}

state_result infer_type_state::process_content(parser& p,
											   const lex::token& token) {
	if (!name_done_) {
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "identifier",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->name_ = std::move(normalized);
		name_done_ = true;
		return state_result::stay();
	}

	if (!constraint_pushed_ && token.is<lex::tokens::extends_token>()) {
		constraint_pushed_ = true;
		node_->extends_keyword_ = token;
		auto constraint_ctx = ctx_;
		constraint_ctx.allows_conditional_types = false;
		// allows_infer propagates: the constraint remains within the
		// extends clause of the enclosing conditional, where further
		// infer declarations stay legal
		// (`T extends infer U extends infer V ? ...`).
		return state_result::push<type_expression_state>(constraint_ctx);
	}

	if (constraint_done_ && token.is<lex::tokens::question_token>() &&
		ctx_.allows_conditional_types) {
		// Microsoft rewinds the constraint tryParse when `?` follows in a
		// conditional-allowed context: `extends V` re-binds as the extends
		// clause of the enclosing conditional and the infer stays bare.
		// Both readings consume identical tokens, so the re-bind is
		// structural — deposit the clause on the parser; the enclosing
		// type_expression_state collects it as this `?` travels up the
		// completion chain.
		p.set_rebound_extends_clause({std::move(node_->extends_keyword_),
									  std::move(node_->constraint_)});
		node_->extends_keyword_ = lex::token{};
		return state_result::complete(std::move(node_)).reprocess();
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result infer_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	node_->constraint_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	constraint_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> infer_type_state::on_eof() {
	if (name_done_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
