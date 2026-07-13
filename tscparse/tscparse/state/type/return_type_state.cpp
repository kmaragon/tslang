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

#include "return_type_state.hpp"
#include <tsclex/tokens/asserts_token.hpp>
#include <tsclex/tokens/is_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include "../../ast/type/this_type_node.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

return_type_state::return_type_state(ast::type_context ctx)
	: ctx_(ctx.nested()) {}

state_result return_type_state::process_content(parser& /*p*/,
												const lex::token& token) {
	if (committed_ && predicate_) {
		// `is` consumed — the narrowed type follows.
		return state_result::push<type_expression_state>(ctx_).reprocess();
	}

	if (predicate_ && predicate_->asserts_) {
		// After `asserts x`: an optional `is T` narrows the assertion.
		if (!predicate_->parameter_name_) {
			if (token.is<lex::tokens::this_token>() ||
				detail::can_be_identifier(token)) {
				lex::token normalized = token;
				if (!token.is<lex::tokens::this_token>()) {
					detail::normalize_identifier(normalized);
				}
				predicate_->parameter_name_ = std::move(normalized);
				return state_result::stay();
			}
			// `asserts` was a plain type name after all.
			lex::token name = std::move(predicate_->asserts_);
			predicate_.reset();
			return state_result::push<type_expression_state>(std::move(name),
															 ctx_)
				.reprocess();
		}
		if (token.is<lex::tokens::is_token>()) {
			committed_ = true;
			predicate_->is_ = token;
			return state_result::stay();
		}
		// Bare `asserts x` — complete without a narrowed type.
		return state_result::complete(std::move(predicate_)).reprocess();
	}

	if (captured_) {
		if (token.is<lex::tokens::is_token>()) {
			committed_ = true;
			predicate_ = std::make_unique<ast::type_predicate_node>();
			predicate_->parameter_name_ = std::move(captured_);
			predicate_->is_ = token;
			return state_result::stay();
		}
		// Not a predicate — the captured token starts a plain type.
		lex::token name = std::move(captured_);
		if (name.is<lex::tokens::this_token>()) {
			return state_result::push<type_expression_state>(
					   std::make_unique<ast::this_type_node>(std::move(name)),
					   ctx_)
				.reprocess();
		}
		return state_result::push<type_expression_state>(std::move(name),
														 ctx_)
			.reprocess();
	}

	if (token.is<lex::tokens::asserts_token>()) {
		predicate_ = std::make_unique<ast::type_predicate_node>();
		predicate_->asserts_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::this_token>() ||
		detail::can_be_identifier(token)) {
		lex::token normalized = token;
		if (!token.is<lex::tokens::this_token>()) {
			detail::normalize_identifier(normalized);
		}
		captured_ = std::move(normalized);
		return state_result::stay();
	}

	return state_result::push<type_expression_state>(ctx_).reprocess();
}

accept_result return_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (predicate_) {
		predicate_->type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return accept_result::complete(std::move(predicate_));
	}
	return accept_result::complete(std::move(child));
}
