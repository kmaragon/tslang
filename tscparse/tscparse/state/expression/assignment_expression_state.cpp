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

#include "assignment_expression_state.hpp"
#include <tsclex/tokens/ampersand_eq_token.hpp>
#include <tsclex/tokens/bar_eq_token.hpp>
#include <tsclex/tokens/caret_eq_token.hpp>
#include <tsclex/tokens/double_ampersand_eq_token.hpp>
#include <tsclex/tokens/double_asterisk_eq_token.hpp>
#include <tsclex/tokens/double_bar_eq_token.hpp>
#include <tsclex/tokens/double_greater_eq_token.hpp>
#include <tsclex/tokens/double_less_eq_token.hpp>
#include <tsclex/tokens/double_question_eq_token.hpp>
#include <tsclex/tokens/eq_greater_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/minus_eq_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/percent_eq_token.hpp>
#include <tsclex/tokens/plus_eq_token.hpp>
#include <tsclex/tokens/asterisk_eq_token.hpp>
#include <tsclex/tokens/slash_eq_token.hpp>
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/triple_greater_eq_token.hpp>
#include <tsclex/tokens/yield_token.hpp>
#include "../../ast/expression/conditional_expression_node.hpp"
#include "../../ast/expression/yield_expression_node.hpp"
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "conditional_expression_state.hpp"
#include "paren_or_arrow_state.hpp"

using namespace tscc::parse::state;

namespace {

bool is_assignment_operator(const tscc::lex::token& token) {
	using namespace tscc::lex::tokens;
	return token.is<eq_token>() || token.is<plus_eq_token>() ||
		   token.is<minus_eq_token>() || token.is<asterisk_eq_token>() ||
		   token.is<slash_eq_token>() || token.is<percent_eq_token>() ||
		   token.is<double_asterisk_eq_token>() ||
		   token.is<double_less_eq_token>() ||
		   token.is<double_greater_eq_token>() ||
		   token.is<triple_greater_eq_token>() ||
		   token.is<ampersand_eq_token>() || token.is<bar_eq_token>() ||
		   token.is<caret_eq_token>() ||
		   token.is<double_ampersand_eq_token>() ||
		   token.is<double_bar_eq_token>() ||
		   token.is<double_question_eq_token>();
}

}  // namespace

assignment_expression_state::assignment_expression_state(
	ast::expression_context ctx)
	: ctx_(ctx) {}

assignment_expression_state::assignment_expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx)
	: ctx_(ctx), node_seed_(std::move(seed)) {}

state_result assignment_expression_state::process_content(
	parser& p, const lex::token& token) {
	if (yield_ && !yield_operand_pushed_) {
		if (token.is<lex::tokens::asterisk_token>() && !yield_asterisk_ &&
			!p.newline_before_current()) {
			yield_asterisk_ = token;
			return state_result::stay();
		}
		// ASI-adjacent: a line break or a closing/separating token ends
		// a bare `yield`; anything else starts the operand.
		if (p.newline_before_current() ||
			token.is<lex::tokens::semicolon_token>() ||
			token.is<lex::tokens::close_paren_token>() ||
			token.is<lex::tokens::close_bracket_token>() ||
			token.is<lex::tokens::close_brace_token>() ||
			token.is<lex::tokens::comma_token>() ||
			token.is<lex::tokens::colon_token>()) {
			return state_result::complete(
					   std::make_unique<ast::yield_expression_node>(
						   std::move(yield_), std::move(yield_asterisk_),
						   nullptr))
				.reprocess();
		}
		yield_operand_pushed_ = true;
		return state_result::push<assignment_expression_state>(ctx_)
			.reprocess();
	}

	if (!init_done_) {
		if (token.is<lex::tokens::yield_token>()) {
			// Modules are strict code: `yield` is always reserved, so
			// the expression reading is unconditional; generator-context
			// validity is a later pass's concern.
			yield_ = token;
			return state_result::stay();
		}
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<conditional_expression_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		return state_result::push<conditional_expression_state>(ctx_)
			.reprocess();
	}

	if (arrow_ && !arrow_->arrow_) {
		// Unreachable by construction: the arrow token is stored before
		// the body push. Kept for the state invariant.
		throw expected_token(token.location(), "'=>'", token->to_string());
	}

	if (lhs_done_ && !op_) {
		if (is_assignment_operator(token)) {
			// The target's validity (variable, property access, or
			// destructuring pattern) is a later-pass concern, matching
			// Microsoft's checker-time TS2364.
			op_ = token;
			return state_result::push<assignment_expression_state>(ctx_);
		}

		if (token.is<lex::tokens::eq_greater_token>() &&
			lhs_->expression_kind() ==
				ast::expression_node::kind::identifier &&
			!p.newline_before_current()) {
			// `x => body` — the identifier becomes the sole parameter.
			// No line terminator is permitted before `=>`.
			arrow_ = std::make_unique<ast::arrow_function_expression_node>();
			auto param = std::make_unique<ast::parameter_node>();
			param->name_ =
				static_cast<const ast::identifier_expression_node*>(
					lhs_.get())
					->name();
			arrow_->parameters_.emplace_back(std::move(param));
			arrow_->arrow_ = token;
			lhs_.reset();

			return state_result::push<arrow_body_state>(ctx_.nested());
		}

		auto* raw = const_cast<ast::expression_node*>(lhs_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
			.reprocess();
	}

	throw expected_token(token.location(), "expression", token->to_string());
}

accept_result assignment_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (arrow_) {
		// The body is an expression or a block statement; the arrow
		// stores it as a generic node.
		arrow_->body_ = std::move(child);
		return accept_result::complete(std::move(arrow_));
	}

	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (yield_operand_pushed_) {
		return accept_result::complete(
			std::make_unique<ast::yield_expression_node>(
				std::move(yield_), std::move(yield_asterisk_),
				std::move(expr)));
	}

	if (op_) {
		return accept_result::complete(
			std::make_unique<ast::assignment_expression_node>(
				std::move(lhs_), std::move(op_), std::move(expr)));
	}

	lhs_ = std::move(expr);
	lhs_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> assignment_expression_state::on_eof() {
	if (yield_ && !yield_operand_pushed_) {
		return state_result::complete(
			std::make_unique<ast::yield_expression_node>(
				std::move(yield_), std::move(yield_asterisk_), nullptr));
	}
	if (lhs_done_ && !op_ && !arrow_) {
		auto* raw = const_cast<ast::expression_node*>(lhs_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
