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

#include "type_expression_state.hpp"
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "type_union_state.hpp"

using namespace tscc::parse::state;

void type_expression_state::reset_column_flags() noexcept {
	ctx_.in_union_member = false;
	ctx_.in_intersection_member = false;
	ctx_.allows_function_types = true;
}

type_expression_state::type_expression_state(ast::type_context ctx)
	: ctx_(ctx) {
	reset_column_flags();
}

type_expression_state::type_expression_state(lex::token first_segment,
											 ast::type_context ctx)
	: ctx_(ctx), seed_(std::move(first_segment)) {
	reset_column_flags();
}

type_expression_state::type_expression_state(
	std::unique_ptr<const ast::type_definition> base, ast::type_context ctx)
	: ctx_(ctx), node_seed_(std::move(base)) {
	reset_column_flags();
}

state_result type_expression_state::process_content(parser& p,
													const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (seed_) {
			return state_result::push<type_union_state>(std::move(seed_),
														ctx_)
				.reprocess();
		}
		if (node_seed_) {
			return state_result::push<type_union_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		return state_result::push<type_union_state>(ctx_).reprocess();
	}

	if (check_done_ && !conditional_) {
		if (auto rebound = p.take_rebound_extends_clause()) {
			// An infer constraint re-bound (`infer U extends V ?` in a
			// conditional-allowed context): the clause becomes this
			// conditional's extends clause and the current token is the
			// `?` that triggered the re-bind, handled below.
			conditional_ = std::make_unique<ast::conditional_type_node>();
			conditional_->check_ = std::move(check_);
			conditional_->extends_keyword_ = std::move(rebound->keyword);
			conditional_->extends_type_ = std::move(rebound->type);
			extends_done_ = true;
		} else if (ctx_.allows_conditional_types &&
				   token.is<lex::tokens::extends_token>() &&
				   !p.newline_before_current()) {
			// Conditionals require `extends` on the same line as the
			// check type; with a line break the check type stands alone
			// and the `extends` belongs to whatever follows.
			auto check = std::move(check_);
			conditional_ = std::make_unique<ast::conditional_type_node>();
			conditional_->check_ = std::move(check);
			conditional_->extends_keyword_ = token;

			// Nested conditionals need parentheses inside the extends
			// clause; infer declarations become legal within it.
			auto clause_ctx = ctx_;
			clause_ctx.allows_conditional_types = false;
			clause_ctx.allows_infer = true;
			return state_result::push<type_expression_state>(clause_ctx);
		} else {
			auto* raw = const_cast<ast::type_definition*>(check_.release());
			return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
				.reprocess();
		}
	}

	auto branch_ctx = ctx_;
	branch_ctx.allows_conditional_types = true;
	branch_ctx.allows_infer = false;

	if (extends_done_ && !true_done_) {
		if (!token.is<lex::tokens::question_token>()) {
			throw expected_token(token.location(), "'?'", token->to_string());
		}
		conditional_->question_ = token;
		return state_result::push<type_expression_state>(branch_ctx);
	}

	if (true_done_ && !false_done_) {
		if (!token.is<lex::tokens::colon_token>()) {
			throw expected_token(token.location(), "':'", token->to_string());
		}
		conditional_->colon_ = token;
		return state_result::push<type_expression_state>(branch_ctx);
	}

	throw expected_token(token.location(), "type", token->to_string());
}

accept_result type_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto type = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));

	if (!check_done_) {
		check_done_ = true;
		check_ = std::move(type);
		return accept_result::stay();
	}

	if (!extends_done_) {
		extends_done_ = true;
		conditional_->extends_type_ = std::move(type);
		return accept_result::stay();
	}

	if (!true_done_) {
		true_done_ = true;
		conditional_->true_type_ = std::move(type);
		return accept_result::stay();
	}

	false_done_ = true;
	conditional_->false_type_ = std::move(type);
	return accept_result::complete(std::move(conditional_));
}

std::optional<state_result> type_expression_state::on_eof() {
	// Only a bare (non-conditional) type can end at EOF; a conditional
	// missing its branches is incomplete.
	if (check_done_ && !conditional_) {
		auto* raw = const_cast<ast::type_definition*>(check_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
