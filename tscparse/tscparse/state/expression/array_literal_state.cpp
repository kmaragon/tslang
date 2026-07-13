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

#include "array_literal_state.hpp"
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../ast/expression/non_null_expression_node.hpp"
#include "../state_result.hpp"
#include "assignment_expression_state.hpp"

using namespace tscc::parse::state;

array_literal_state::array_literal_state(lex::token open_bracket,
										 ast::expression_context ctx)
	: node_(std::make_unique<ast::array_literal_expression_node>(
		  std::move(open_bracket))),
	  ctx_(ctx.nested()) {}

state_result array_literal_state::process(parser& /*p*/,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::close_bracket_token>()) {
		node_->close_bracket_ = token;
		return state_result::complete(std::move(node_));
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (!elem_filled_) {
			// Elision — a hole in the array.
			node_->elements_.emplace_back(nullptr);
		}
		elem_filled_ = false;
		return state_result::stay();
	}

	if (token.is<lex::tokens::triple_dot_token>()) {
		ellipsis_ = token;
		return state_result::push<assignment_expression_state>(ctx_);
	}

	return state_result::push<assignment_expression_state>(ctx_).reprocess();
}

accept_result array_literal_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	if (ellipsis_) {
		expr = std::make_unique<ast::spread_element_expression_node>(
			std::move(ellipsis_), std::move(expr));
		ellipsis_ = lex::token{};
	}
	node_->elements_.emplace_back(std::move(expr));
	elem_filled_ = true;
	return accept_result::stay();
}
