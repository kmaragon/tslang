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

#include "type_operator_state.hpp"
#include <tsclex/tokens/infer_token.hpp>
#include <tsclex/tokens/keyof_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/symbol_token.hpp>
#include <tsclex/tokens/unique_token.hpp>
#include "../../ast/type/keyword_type_node.hpp"
#include "../../ast/type/type_operator_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/infer_only_in_conditional_extends.hpp"
#include "../../error/readonly_only_on_array_and_tuple_types.hpp"
#include "../state_result.hpp"
#include "infer_type_state.hpp"
#include "type_postfix_state.hpp"

using namespace tscc::parse::state;

type_operator_state::type_operator_state(ast::type_context ctx) : ctx_(ctx) {}

type_operator_state::type_operator_state(lex::token first_segment,
										 ast::type_context ctx)
	: ctx_(ctx), seed_(std::move(first_segment)) {}

type_operator_state::type_operator_state(
	std::unique_ptr<const ast::type_definition> base, ast::type_context ctx)
	: ctx_(ctx), node_seed_(std::move(base)) {}

state_result type_operator_state::process_content(parser& /*p*/,
												  const lex::token& token) {
	if (!operator_token_) {
		if (seed_) {
			return state_result::push<type_postfix_state>(std::move(seed_),
														  ctx_)
				.reprocess();
		}
		if (node_seed_) {
			return state_result::push<type_postfix_state>(
					   std::move(node_seed_), ctx_)
				.reprocess();
		}
		if (token.is<lex::tokens::keyof_token>() ||
			token.is<lex::tokens::readonly_token>() ||
			token.is<lex::tokens::unique_token>()) {
			operator_token_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::infer_token>()) {
			if (!ctx_.allows_infer) {
				throw infer_only_in_conditional_extends(token.location());
			}
			return state_result::push<infer_type_state>(token, ctx_);
		}
		return state_result::push<type_postfix_state>(ctx_).reprocess();
	}

	if (!operand_started_) {
		operand_started_ = true;
		// The operand's first token anchors operand-legality errors,
		// matching Microsoft's grammarErrorOnFirstToken(node.type).
		operand_location_ = token.location();
		operand_text_ = token->to_string();
		// Operator operands cannot use bare function type notation
		// (`keyof () => T` is illegal; parenthesize instead).
		auto operand_ctx = ctx_;
		operand_ctx.allows_function_types = false;
		return state_result::push<type_operator_state>(operand_ctx)
			.reprocess();
	}

	throw expected_token(token.location(), "type", token->to_string());
}

accept_result type_operator_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!operator_token_) {
		return accept_result::complete(std::move(child));
	}

	auto operand = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));

	if (operator_token_.is<lex::tokens::readonly_token>()) {
		// `readonly` requires an array or tuple *literal* type, so a
		// parenthesized operand fails even when the inner type qualifies
		// (`readonly (string[])` is TS1354). Microsoft anchors the error
		// on the operator node, i.e. the keyword itself.
		if (operand->parenthesized() ||
			(operand->type_kind() != ast::type_definition::kind::array &&
			 operand->type_kind() != ast::type_definition::kind::tuple)) {
			throw readonly_only_on_array_and_tuple_types(
				operator_token_.location());
		}
		auto node = std::make_unique<ast::type_operator_node>(
			std::move(operator_token_),
			ast::type_operator_node::operator_kind::readonly_kind);
		node->operand_ = std::move(operand);
		return accept_result::complete(std::move(node));
	}

	if (operator_token_.is<lex::tokens::unique_token>()) {
		// The operand must be the bare `symbol` keyword; `unique (symbol)`
		// fails because Microsoft compares the operand node kind directly
		// and a parenthesized type is not the symbol keyword.
		const auto* keyword =
			operand->type_kind() == ast::type_definition::kind::keyword &&
					!operand->parenthesized()
				? static_cast<const ast::keyword_type_node*>(operand.get())
				: nullptr;
		if (!keyword ||
			!keyword->keyword().is<lex::tokens::symbol_token>()) {
			throw expected_token(operand_location_, "'symbol'",
								 operand_text_);
		}
		auto node = std::make_unique<ast::type_operator_node>(
			std::move(operator_token_),
			ast::type_operator_node::operator_kind::unique);
		node->operand_ = std::move(operand);
		return accept_result::complete(std::move(node));
	}

	auto node = std::make_unique<ast::type_operator_node>(
		std::move(operator_token_),
		ast::type_operator_node::operator_kind::keyof);
	node->operand_ = std::move(operand);
	return accept_result::complete(std::move(node));
}
