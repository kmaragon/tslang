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

#include "expression_state.hpp"
#include <tsclex/tokens/comma_token.hpp>
#include "../../ast/expression/binary_expression_node.hpp"
#include "../state_result.hpp"
#include "assignment_expression_state.hpp"

using namespace tscc::parse::state;

expression_state::expression_state(ast::expression_context ctx) : ctx_(ctx) {}

expression_state::expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx)
	: ctx_(ctx), node_seed_(std::move(seed)) {}

state_result expression_state::process_content(parser& /*p*/,
											   const lex::token& token) {
	if (!init_done_) {
		init_done_ = true;
		if (node_seed_) {
			return state_result::push<assignment_expression_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		return state_result::push<assignment_expression_state>(ctx_)
			.reprocess();
	}

	if (token.is<lex::tokens::comma_token>()) {
		comma_ = token;
		return state_result::push<assignment_expression_state>(ctx_);
	}

	auto* raw = const_cast<ast::expression_node*>(node_.release());
	return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
		.reprocess();
}

accept_result expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	if (comma_) {
		node_ = std::make_unique<ast::binary_expression_node>(
			std::move(node_), std::move(comma_), std::move(expr));
		comma_ = lex::token{};
	} else {
		node_ = std::move(expr);
	}
	return accept_result::stay();
}

std::optional<state_result> expression_state::on_eof() {
	if (node_ && !comma_) {
		auto* raw = const_cast<ast::expression_node*>(node_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	return std::nullopt;
}
