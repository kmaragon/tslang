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

#include "binary_expression_state.hpp"
#include <tsclex/tokens/ampersand_token.hpp>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/bar_token.hpp>
#include <tsclex/tokens/caret_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/double_ampersand_token.hpp>
#include <tsclex/tokens/double_asterisk_token.hpp>
#include <tsclex/tokens/double_bar_token.hpp>
#include <tsclex/tokens/double_eq_token.hpp>
#include <tsclex/tokens/double_greater_token.hpp>
#include <tsclex/tokens/double_less_token.hpp>
#include <tsclex/tokens/double_question_token.hpp>
#include <tsclex/tokens/exclamation_eq_eq_token.hpp>
#include <tsclex/tokens/exclamation_eq_token.hpp>
#include <tsclex/tokens/greater_eq_token.hpp>
#include <tsclex/tokens/greater_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/instanceof_token.hpp>
#include <tsclex/tokens/less_eq_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/percent_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/satisfies_token.hpp>
#include <tsclex/tokens/slash_token.hpp>
#include <tsclex/tokens/triple_eq_token.hpp>
#include <tsclex/tokens/triple_greater_token.hpp>
#include "../../ast/expression/binary_expression_node.hpp"
#include "../../ast/expression/type_assertion_expression_node.hpp"
#include "../../ast/expression/unary_expression_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/expression_precedence_errors.hpp"
#include "../state_result.hpp"
#include "../type/type_expression_state.hpp"
#include "unary_expression_state.hpp"

using namespace tscc::parse::state;

namespace {

/// Operator precedence per Microsoft's getBinaryOperatorPrecedence;
/// 0 means "not a binary operator here".
struct precedence_classifier {
	bool allows_in;

	int operator()(const tscc::lex::tokens::double_question_token&) const { return 4; }
	int operator()(const tscc::lex::tokens::double_bar_token&) const { return 5; }
	int operator()(const tscc::lex::tokens::double_ampersand_token&) const { return 6; }
	int operator()(const tscc::lex::tokens::bar_token&) const { return 7; }
	int operator()(const tscc::lex::tokens::caret_token&) const { return 8; }
	int operator()(const tscc::lex::tokens::ampersand_token&) const { return 9; }

	int operator()(const tscc::lex::tokens::double_eq_token&) const { return 10; }
	int operator()(const tscc::lex::tokens::exclamation_eq_token&) const { return 10; }
	int operator()(const tscc::lex::tokens::triple_eq_token&) const { return 10; }
	int operator()(const tscc::lex::tokens::exclamation_eq_eq_token&) const { return 10; }

	int operator()(const tscc::lex::tokens::less_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::greater_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::less_eq_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::greater_eq_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::instanceof_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::in_token&) const {
		return allows_in ? 11 : 0;
	}
	int operator()(const tscc::lex::tokens::as_token&) const { return 11; }
	int operator()(const tscc::lex::tokens::satisfies_token&) const { return 11; }

	int operator()(const tscc::lex::tokens::double_less_token&) const { return 12; }
	int operator()(const tscc::lex::tokens::double_greater_token&) const { return 12; }
	int operator()(const tscc::lex::tokens::triple_greater_token&) const { return 12; }

	int operator()(const tscc::lex::tokens::plus_token&) const { return 13; }
	int operator()(const tscc::lex::tokens::minus_token&) const { return 13; }

	int operator()(const tscc::lex::tokens::asterisk_token&) const { return 14; }
	int operator()(const tscc::lex::tokens::slash_token&) const { return 14; }
	int operator()(const tscc::lex::tokens::percent_token&) const { return 14; }

	int operator()(const tscc::lex::tokens::double_asterisk_token&) const { return 15; }

	int operator()(const tscc::lex::tokens::basic_token&) const { return 0; }
};

bool is_type_operator(const tscc::lex::token& token) {
	return token.is<tscc::lex::tokens::as_token>() ||
		   token.is<tscc::lex::tokens::satisfies_token>();
}

bool is_right_associative(const tscc::lex::token& token) {
	return token.is<tscc::lex::tokens::double_asterisk_token>();
}

/// The `||`/`&&` operator token of an unparenthesized logical binary
/// operand, or nullptr — the TS5076 mixing test.
const tscc::lex::token* logical_operator_of(
	const tscc::parse::ast::expression_node& operand) {
	using tscc::parse::ast::expression_node;
	if (operand.expression_kind() != expression_node::kind::binary) {
		return nullptr;
	}
	auto& op = static_cast<const tscc::parse::ast::binary_expression_node&>(
				   operand)
				   .op();
	if (op.is<tscc::lex::tokens::double_bar_token>() ||
		op.is<tscc::lex::tokens::double_ampersand_token>()) {
		return &op;
	}
	return nullptr;
}

}  // namespace

binary_expression_state::binary_expression_state(ast::expression_context ctx,
												 int min_precedence)
	: ctx_(ctx), min_precedence_(min_precedence) {}

binary_expression_state::binary_expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx, int min_precedence)
	: ctx_(ctx),
	  node_seed_(std::move(seed)),
	  min_precedence_(min_precedence) {}

state_result binary_expression_state::process_content(parser& /*p*/,
													   const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<unary_expression_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		// The reprocessed first token starts the whole expression —
		// TS5076 reports there, per Microsoft.
		start_location_ = token.location();
		return state_result::push<unary_expression_state>(ctx_).reprocess();
	}

	if (type_rhs_) {
		// `as` awaiting its right-hand side: `const` is the const
		// assertion, anything else starts a type.
		if (token.is<lex::tokens::const_token>()) {
			left_ = std::make_unique<ast::type_assertion_expression_node>(
				std::move(left_), std::move(op_), token);
			type_rhs_ = false;
			return state_result::stay();
		}
		return state_result::push<type_expression_state>(ast::type_context{})
			.reprocess();
	}

	const int prec = token.visit(precedence_classifier{ctx_.allows_in});
	if (prec == 0 || prec < min_precedence_) {
		auto* raw = const_cast<ast::expression_node*>(left_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
			.reprocess();
	}

	if (token.is<lex::tokens::double_asterisk_token>() &&
		left_->expression_kind() == ast::expression_node::kind::unary) {
		// `-a ** b` — an unannotated unary never binds under `**`.
		auto& unary_op =
			static_cast<const ast::unary_expression_node&>(*left_).op();
		throw unary_not_allowed_in_exponentiation(unary_op.location(),
												  unary_op->to_string());
	}

	if (token.is<lex::tokens::double_question_token>()) {
		// `a || b ?? c` — the folded logical left may not mix with `??`.
		if (const auto* logical = logical_operator_of(*left_)) {
			throw nullish_cannot_be_mixed(
				start_location_ ? *start_location_ : token.location(),
				(*logical)->to_string(), token->to_string());
		}
	}

	op_ = token;
	if (is_type_operator(token)) {
		type_rhs_ = true;
		return state_result::stay();
	}

	return state_result::push<binary_expression_state>(
		ctx_, is_right_associative(token) ? prec : prec + 1);
}

accept_result binary_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (type_rhs_) {
		auto type = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		left_ = std::make_unique<ast::type_assertion_expression_node>(
			std::move(left_), std::move(op_), std::move(type));
		type_rhs_ = false;
		return accept_result::stay();
	}

	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (!left_done_) {
		left_ = std::move(expr);
		left_done_ = true;
		return accept_result::stay();
	}

	if (op_.is<lex::tokens::double_question_token>()) {
		// `a ?? b || c` — the higher-precedence logical right-hand side
		// may not mix with `??` unparenthesized.
		if (const auto* logical = logical_operator_of(*expr)) {
			throw nullish_cannot_be_mixed(
				start_location_ ? *start_location_ : op_.location(),
				op_->to_string(), (*logical)->to_string());
		}
	}

	left_ = std::make_unique<ast::binary_expression_node>(
		std::move(left_), std::move(op_), std::move(expr));
	return accept_result::stay();
}

std::optional<state_result> binary_expression_state::on_eof() {
	if (left_done_ && !op_ && !type_rhs_) {
		auto* raw = const_cast<ast::expression_node*>(left_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
