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

#include "parameter_state.hpp"
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../error/private_identifiers_cannot_be_used_as_parameters.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

parameter_state::parameter_state(ast::type_context ctx)
	: ctx_(ctx), node_(std::make_unique<ast::parameter_node>()) {}

parameter_state::parameter_state(lex::token name, ast::type_context ctx)
	: ctx_(ctx),
	  node_(std::make_unique<ast::parameter_node>()),
	  name_done_(true) {
	node_->name_ = std::move(name);
}

state_result parameter_state::process(parser& /*p*/,
									  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!name_done_) {
		if (token.is<lex::tokens::triple_dot_token>() && !node_->ellipsis_) {
			node_->ellipsis_ = token;
			return state_result::stay();
		}
		// TODO: open_brace_token / open_bracket_token -> destructuring
		// binding patterns (`({a, b}: T)`, `([x, y]: T)`) once expression
		// binding patterns exist.
		if (detail::is_private_identifier(token)) {
			throw private_identifiers_cannot_be_used_as_parameters(
				token.location());
		}
		if (token.is<lex::tokens::this_token>()) {
			node_->name_ = token;
			name_done_ = true;
			return state_result::stay();
		}
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "parameter name",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->name_ = std::move(normalized);
		name_done_ = true;
		return state_result::stay();
	}

	if (token.is<lex::tokens::question_token>() && !node_->question_ &&
		!node_->colon_) {
		node_->question_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::colon_token>() && !node_->colon_) {
		// allows_infer propagates: `T extends (a: infer P) => R ? P : never`
		// declares P inside a parameter annotation.
		node_->colon_ = token;
		return state_result::push<type_expression_state>(ctx_);
	}

	if (token.is<lex::tokens::eq_token>()) {
		// TODO: Microsoft parses a parameter initializer here and reports
		// TS2371 ("A parameter initializer is only allowed in a function
		// or constructor implementation") at check time; without an
		// expression grammar this surfaces as a parse error instead.
		throw expected_token(token.location(), "',' or ')'",
							 token->to_string());
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result parameter_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));
	node_->type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(std::move(node_));
}
