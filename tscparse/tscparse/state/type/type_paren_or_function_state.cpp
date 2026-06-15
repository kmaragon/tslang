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

#include "type_paren_or_function_state.hpp"
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/eq_greater_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../ast/type/function_type_node.hpp"
#include "../../ast/type/this_type_node.hpp"
#include "../../ast/type/type_reference_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/function_type_must_be_parenthesized_in_intersection.hpp"
#include "../../error/function_type_must_be_parenthesized_in_union.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "parameter_list_state.hpp"
#include "parameter_state.hpp"
#include "return_type_state.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

type_paren_or_function_state::type_paren_or_function_state(
	lex::token open_paren, ast::type_context ctx)
	: ctx_(ctx), open_paren_(std::move(open_paren)) {}

tscc::parse::ast::type_context type_paren_or_function_state::inner_context()
	const noexcept {
	auto inner = ctx_;
	inner.allows_conditional_types = true;
	inner.allows_function_types = true;
	return inner;
}

void type_paren_or_function_state::check_function_allowed(
	const lex::source_location& location) const {
	if (!ctx_.allows_function_types) {
		throw expected_token(location, "type", "(");
	}
	if (ctx_.in_union_member) {
		throw function_type_must_be_parenthesized_in_union(location);
	}
	if (ctx_.in_intersection_member) {
		throw function_type_must_be_parenthesized_in_intersection(location);
	}
}

state_result type_paren_or_function_state::process(parser& /*p*/,
												   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	// Parenthesized path: inner type accepted, expect `)`.
	if (paren_path_) {
		if (!token.is<lex::tokens::close_paren_token>()) {
			throw expected_token(token.location(), "')'",
								 token->to_string());
		}
		auto* raw = const_cast<ast::type_definition*>(inner_.release());
		raw->parenthesized_ = true;
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}

	// Function path: after params, expect `=>` then the return type.
	if (function_path_) {
		if (params_done_ && !return_pushed_) {
			if (!token.is<lex::tokens::eq_greater_token>()) {
				throw expected_token(token.location(), "'=>'",
									 token->to_string());
			}
			return_pushed_ = true;
			arrow_ = token;
			// allows_infer propagates so `T extends () => infer R ? R : X`
			// can declare R inside the return type.
			return state_result::push<return_type_state>(ctx_);
		}
		throw expected_token(token.location(), "'=>'", token->to_string());
	}

	// Ambiguous `(name)`: function iff `=>` follows the close paren.
	if (after_close_ambiguous_) {
		after_close_ambiguous_ = false;
		// A private name is never a parameter, so `(#x) =>` stays on the
		// parenthesized-type path and the `=>` errors in the parent
		// (Microsoft reports TS1005 there).
		if (token.is<lex::tokens::eq_greater_token>() &&
			!detail::is_private_identifier(captured_name_)) {
			check_function_allowed(token.location());
			function_path_ = true;
			return_pushed_ = true;
			arrow_ = token;

			auto param = std::make_unique<ast::parameter_node>();
			param->name_ = std::move(captured_name_);
			parameters_.emplace_back(std::move(param));

			return state_result::push<return_type_state>(ctx_);
		}

		// Parenthesized single-token type; reproduce the inner node the
		// reference/this primary would have built.
		if (captured_name_.is<lex::tokens::this_token>()) {
			auto this_node =
				std::make_unique<ast::this_type_node>(captured_name_);
			this_node->parenthesized_ = true;
			return state_result::complete(std::move(this_node)).reprocess();
		}
		auto ref = std::make_unique<ast::type_reference_node>();
		ref->name_.segments_.emplace_back(std::move(captured_name_));
		ref->parenthesized_ = true;
		return state_result::complete(std::move(ref)).reprocess();
	}

	// Captured-identifier lookahead: the token after the name decides.
	if (captured_name_) {
		if (token.is<lex::tokens::colon_token>() ||
			token.is<lex::tokens::question_token>() ||
			token.is<lex::tokens::comma_token>()) {
			if (detail::is_private_identifier(captured_name_)) {
				// Microsoft never treats a private name as a parameter
				// start, so `(#a:` keeps the parenthesized-type reading
				// and fails here: TS1005 "')' expected.".
				throw expected_token(token.location(), "')'",
									 token->to_string());
			}
			check_function_allowed(token.location());
			function_path_ = true;
			return state_result::push<parameter_list_state>(
					   &parameters_, &close_paren_,
					   std::move(captured_name_), ctx_)
				.reprocess();
		}

		if (token.is<lex::tokens::close_paren_token>()) {
			close_paren_ = token;
			after_close_ambiguous_ = true;
			return state_result::stay();
		}

		if (captured_name_.is<lex::tokens::this_token>()) {
			// `(this` followed by a type continuation (`[`, `|`, etc.):
			// parenthesized this type.
			paren_path_ = true;
			return state_result::push<type_expression_state>(
					   std::make_unique<ast::this_type_node>(
						   std::move(captured_name_)),
					   inner_context())
				.reprocess();
		}

		paren_path_ = true;
		return state_result::push<type_expression_state>(
				   std::move(captured_name_), inner_context())
			.reprocess();
	}

	// First token after `(`.
	if (token.is<lex::tokens::close_paren_token>()) {
		// `()` can only start a function type.
		check_function_allowed(token.location());
		function_path_ = true;
		params_done_ = true;
		close_paren_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::triple_dot_token>()) {
		check_function_allowed(token.location());
		function_path_ = true;
		return state_result::push<parameter_list_state>(&parameters_,
														&close_paren_, ctx_)
			.reprocess();
	}

	if (token.is<lex::tokens::this_token>() ||
		detail::can_be_identifier(token)) {
		lex::token normalized = token;
		if (!token.is<lex::tokens::this_token>()) {
			detail::normalize_identifier(normalized);
		}
		captured_name_ = std::move(normalized);
		return state_result::stay();
	}

	// TODO: open_brace_token / open_bracket_token can also begin
	// destructuring binding-pattern parameters (`({a}: T) => U`); they
	// currently always resolve to a parenthesized object/tuple type.
	paren_path_ = true;
	return state_result::push<type_expression_state>(inner_context())
		.reprocess();
}

accept_result type_paren_or_function_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		// parameter_list_state completes with nullptr after storing the
		// parameters and close paren through the member pointers.
		params_done_ = true;
		return accept_result::stay();
	}

	if (paren_path_) {
		inner_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return accept_result::stay();
	}

	// Function return type completed.
	auto node = std::make_unique<ast::function_type_node>();
	node->open_paren_ = std::move(open_paren_);
	node->parameters_ = std::move(parameters_);
	node->close_paren_ = std::move(close_paren_);
	node->arrow_ = std::move(arrow_);
	node->return_type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(std::move(node));
}
