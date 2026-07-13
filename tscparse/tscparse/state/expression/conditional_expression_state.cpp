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

#include "conditional_expression_state.hpp"
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../ast/expression/conditional_expression_node.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "assignment_expression_state.hpp"
#include "binary_expression_state.hpp"

using namespace tscc::parse::state;

conditional_expression_state::conditional_expression_state(
	ast::expression_context ctx)
	: ctx_(ctx) {}

conditional_expression_state::conditional_expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx)
	: ctx_(ctx), node_seed_(std::move(seed)) {}

conditional_expression_state::conditional_expression_state(
	std::unique_ptr<const ast::expression_node> condition, lex::token question,
	ast::expression_context ctx)
	: ctx_(ctx),
	  condition_(std::move(condition)),
	  question_(std::move(question)),
	  init_done_(true),
	  condition_done_(true) {}

state_result conditional_expression_state::process_content(
	parser& /*p*/, const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<binary_expression_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		return state_result::push<binary_expression_state>(ctx_).reprocess();
	}

	if (condition_done_ && !true_done_ && question_ && !when_true_) {
		// The `?` was consumed (either here or by the seeding cover
		// state); the true branch begins with this token. `in` is
		// always legal inside the branches.
		auto branch_ctx = ctx_.nested();
		branch_ctx.in_conditional_true_branch = true;
		return state_result::push<assignment_expression_state>(branch_ctx)
			.reprocess();
	}

	if (condition_done_ && !question_) {
		if (token.is<lex::tokens::question_token>()) {
			question_ = token;
			return state_result::stay();
		}
		auto* raw = const_cast<ast::expression_node*>(condition_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
			.reprocess();
	}

	if (true_done_ && !colon_) {
		if (token.is<lex::tokens::colon_token>()) {
			colon_ = token;
			return state_result::push<assignment_expression_state>(
				ctx_.nested());
		}
		throw expected_token(token.location(), "':'", token->to_string());
	}

	throw expected_token(token.location(), "expression", token->to_string());
}

accept_result conditional_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (!condition_done_) {
		condition_ = std::move(expr);
		condition_done_ = true;
		return accept_result::stay();
	}

	if (!true_done_) {
		when_true_ = std::move(expr);
		true_done_ = true;
		return accept_result::stay();
	}

	return accept_result::complete(
		std::make_unique<ast::conditional_expression_node>(
			std::move(condition_), std::move(question_),
			std::move(when_true_), std::move(colon_), std::move(expr)));
}

std::optional<state_result> conditional_expression_state::on_eof() {
	if (condition_done_ && !question_) {
		auto* raw = const_cast<ast::expression_node*>(condition_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
