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

#include "async_dispatch_state.hpp"
#include <tsclex/tokens/eq_greater_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../ast/expression/function_expression_node.hpp"
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/function_node.hpp"
#include "../../parser.hpp"
#include "../function_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "paren_or_arrow_state.hpp"

using namespace tscc::parse::state;

namespace {

std::unique_ptr<tscc::parse::ast::identifier_expression_node>
async_as_identifier(tscc::lex::token async_keyword) {
	tscc::parse::state::detail::normalize_identifier(async_keyword);
	return std::make_unique<tscc::parse::ast::identifier_expression_node>(
		std::move(async_keyword));
}

}  // namespace

async_expression_dispatch_state::async_expression_dispatch_state(
	lex::token async_keyword, ast::expression_context ctx)
	: async_(std::move(async_keyword)), ctx_(ctx) {}

state_result async_expression_dispatch_state::process(parser& p,
													  const lex::token& token) {
	if (captured_ident_) {
		if (token.is<lex::tokens::eq_greater_token>() &&
			!p.newline_before_current()) {
			arrow_ = std::make_unique<ast::arrow_function_expression_node>();
			arrow_->async_ = std::move(async_);
			auto param = std::make_unique<ast::parameter_node>();
			param->name_ = std::move(captured_ident_);
			arrow_->parameters_.emplace_back(std::move(param));
			arrow_->arrow_ = token;
			captured_ident_ = lex::token{};
			return state_result::push<arrow_body_state>(ctx_.nested());
		}
		// `async` was a plain identifier; hand the lookahead back.
		p.inject_token(std::move(captured_ident_));
		captured_ident_ = lex::token{};
		return state_result::complete(async_as_identifier(std::move(async_)))
			.reprocess();
	}

	if (p.newline_before_current()) {
		// A line break after `async` ends the modifier reading.
		return state_result::complete(async_as_identifier(std::move(async_)))
			.reprocess();
	}

	if (token.is<lex::tokens::function_token>()) {
		return state_result::push<function_state>(std::move(async_), token,
												  /*allow_anonymous=*/true);
	}

	if (token.is<lex::tokens::open_paren_token>()) {
		return state_result::push<paren_or_arrow_state>(token, ctx_,
														std::move(async_));
	}

	if (detail::can_be_identifier(token)) {
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		captured_ident_ = std::move(normalized);
		return state_result::stay();
	}

	return state_result::complete(async_as_identifier(std::move(async_)))
		.reprocess();
}

accept_result async_expression_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (arrow_) {
		arrow_->body_ = std::move(child);
		return accept_result::complete(std::move(arrow_));
	}
	if (child->node_kind() == ast::ast_node::kind::function_kind) {
		auto fn = std::unique_ptr<const ast::function_node>(
			static_cast<const ast::function_node*>(child.release()));
		return accept_result::complete(
			std::make_unique<ast::function_expression_node>(std::move(fn)));
	}
	// The paren cover already produced the finished expression.
	return accept_result::complete(std::move(child));
}
