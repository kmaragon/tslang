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

#include "function_type_state.hpp"
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/eq_greater_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../ast/type/constructor_type_node.hpp"
#include "../../ast/type/function_type_node.hpp"
#include "../../error/constructor_type_must_be_parenthesized_in_intersection.hpp"
#include "../../error/constructor_type_must_be_parenthesized_in_union.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/function_type_must_be_parenthesized_in_intersection.hpp"
#include "../../error/function_type_must_be_parenthesized_in_union.hpp"
#include "../state_result.hpp"
#include "parameter_list_state.hpp"
#include "return_type_state.hpp"
#include "type_expression_state.hpp"
#include "type_parameter_list_state.hpp"

using namespace tscc::parse::state;

function_type_state::function_type_state(ast::type_context ctx) : ctx_(ctx) {}

state_result function_type_state::process(parser& /*p*/,
										  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!header_done_) {
		if (token.is<lex::tokens::abstract_token>() && !abstract_ && !new_) {
			abstract_ = token;
			return state_result::stay();
		}

		if (token.is<lex::tokens::new_token>() && !new_) {
			if (!ctx_.allows_function_types) {
				throw expected_token(token.location(), "type",
									 token->to_string());
			}
			if (ctx_.in_union_member) {
				throw constructor_type_must_be_parenthesized_in_union(
					token.location());
			}
			if (ctx_.in_intersection_member) {
				throw constructor_type_must_be_parenthesized_in_intersection(
					token.location());
			}
			new_ = token;
			return state_result::stay();
		}

		if (abstract_ && !new_) {
			throw expected_token(token.location(), "'new'",
								 token->to_string());
		}

		if (token.is<lex::tokens::less_token>() && !less_than_) {
			if (!new_) {
				if (!ctx_.allows_function_types) {
					throw expected_token(token.location(), "type",
										 token->to_string());
				}
				if (ctx_.in_union_member) {
					throw function_type_must_be_parenthesized_in_union(
						token.location());
				}
				if (ctx_.in_intersection_member) {
					throw function_type_must_be_parenthesized_in_intersection(
						token.location());
				}
			}
			less_than_ = token;
			return state_result::push<type_parameter_list_state>(
				&type_parameters_, &greater_than_);
		}

		header_done_ = true;
		if (!token.is<lex::tokens::open_paren_token>()) {
			throw expected_token(token.location(), "'('",
								 token->to_string());
		}
		open_paren_ = token;
		return state_result::push<parameter_list_state>(&parameters_,
														&close_paren_, ctx_);
	}

	if (params_done_ && !return_pushed_) {
		if (!token.is<lex::tokens::eq_greater_token>()) {
			throw expected_token(token.location(), "'=>'",
								 token->to_string());
		}
		return_pushed_ = true;
		arrow_ = token;
		// allows_infer propagates: `T extends () => infer R ? R : never`
		// declares R inside the return type.
		return state_result::push<return_type_state>(ctx_);
	}

	throw expected_token(token.location(), "'=>'", token->to_string());
}

accept_result function_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		// Type parameter and parameter lists complete with nullptr after
		// storing their results through the member pointers.
		if (header_done_) {
			params_done_ = true;
		}
		return accept_result::stay();
	}

	auto return_type = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));

	if (new_) {
		auto node = std::make_unique<ast::constructor_type_node>();
		node->abstract_ = std::move(abstract_);
		node->new_ = std::move(new_);
		node->less_than_ = std::move(less_than_);
		node->type_parameters_ = std::move(type_parameters_);
		node->greater_than_ = std::move(greater_than_);
		node->open_paren_ = std::move(open_paren_);
		node->parameters_ = std::move(parameters_);
		node->close_paren_ = std::move(close_paren_);
		node->arrow_ = std::move(arrow_);
		node->return_type_ = std::move(return_type);
		return accept_result::complete(std::move(node));
	}

	auto node = std::make_unique<ast::function_type_node>();
	node->less_than_ = std::move(less_than_);
	node->type_parameters_ = std::move(type_parameters_);
	node->greater_than_ = std::move(greater_than_);
	node->open_paren_ = std::move(open_paren_);
	node->parameters_ = std::move(parameters_);
	node->close_paren_ = std::move(close_paren_);
	node->arrow_ = std::move(arrow_);
	node->return_type_ = std::move(return_type);
	return accept_result::complete(std::move(node));
}
