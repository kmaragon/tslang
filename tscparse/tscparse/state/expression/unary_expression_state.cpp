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

#include "unary_expression_state.hpp"
#include <tsclex/tokens/await_token.hpp>
#include <tsclex/tokens/delete_token.hpp>
#include <tsclex/tokens/double_minus_token.hpp>
#include <tsclex/tokens/double_plus_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/tilde_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tsclex/tokens/void_token.hpp>
#include "../../ast/expression/unary_expression_node.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "lhs_expression_state.hpp"

using namespace tscc::parse::state;

namespace {

bool is_prefix_unary(const tscc::lex::token& token) {
	using namespace tscc::lex::tokens;
	return token.is<plus_token>() || token.is<minus_token>() ||
		   token.is<exclamation_token>() || token.is<tilde_token>() ||
		   token.is<typeof_token>() || token.is<void_token>() ||
		   token.is<delete_token>() || token.is<await_token>();
}

bool is_update_op(const tscc::lex::token& token) {
	return token.is<tscc::lex::tokens::double_plus_token>() ||
		   token.is<tscc::lex::tokens::double_minus_token>();
}

}  // namespace

unary_expression_state::unary_expression_state(ast::expression_context ctx)
	: ctx_(ctx) {}

unary_expression_state::unary_expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx)
	: ctx_(ctx), node_seed_(std::move(seed)) {}

state_result unary_expression_state::process_content(parser& p,
													  const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<lhs_expression_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		if (is_prefix_unary(token)) {
			op_ = token;
			return state_result::push<unary_expression_state>(ctx_);
		}
		if (is_update_op(token)) {
			// `-a ** b` (unary under `**`) is TS17006 — enforced at the
			// binary level, where the `**` becomes visible.
			op_ = token;
			update_ = true;
			return state_result::push<unary_expression_state>(ctx_);
		}
		return state_result::push<lhs_expression_state>(ctx_).reprocess();
	}

	if (operand_done_) {
		if (is_update_op(token) && !p.newline_before_current()) {
			// Postfix update binds only on the same line (ASI would
			// otherwise change `a\n++b` semantics).
			return state_result::complete(
				std::make_unique<ast::update_expression_node>(
					token, std::move(operand_), /*prefix=*/false));
		}
		auto* raw = const_cast<ast::expression_node*>(operand_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
			.reprocess();
	}

	// Unreachable: a child is always in flight between init and accept.
	return state_result::stay();
}

accept_result unary_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (op_) {
		if (update_) {
			return accept_result::complete(
				std::make_unique<ast::update_expression_node>(
					std::move(op_), std::move(expr), /*prefix=*/true));
		}
		return accept_result::complete(
			std::make_unique<ast::unary_expression_node>(std::move(op_),
														 std::move(expr)));
	}

	operand_ = std::move(expr);
	operand_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> unary_expression_state::on_eof() {
	if (operand_done_) {
		auto* raw = const_cast<ast::expression_node*>(operand_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
