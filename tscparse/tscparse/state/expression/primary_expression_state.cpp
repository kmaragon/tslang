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

#include "primary_expression_state.hpp"
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/false_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/jsx_element_start_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/interpolated_string_start_token.hpp>
#include <tsclex/tokens/null_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/regex_token.hpp>
#include <tsclex/tokens/super_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/true_token.hpp>
#include <tsclex/tokens/undefined_token.hpp>
#include "../../ast/expression/class_expression_node.hpp"
#include "../../ast/expression/function_expression_node.hpp"
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/expression/literal_expression_node.hpp"
#include "../../ast/expression/this_expression_node.hpp"
#include "../../error/expression_expected.hpp"
#include "../../parser.hpp"
#include "../class_state.hpp"
#include "../decorated_class_state.hpp"
#include "async_dispatch_state.hpp"
#include "../function_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "array_literal_state.hpp"
#include "object_literal_state.hpp"
#include "paren_or_arrow_state.hpp"
#include "angle_expression_state.hpp"
#include "import_expression_state.hpp"
#include "jsx_element_state.hpp"
#include "template_literal_expression_state.hpp"

using namespace tscc::parse::state;

primary_expression_state::primary_expression_state(ast::expression_context ctx)
	: ctx_(ctx) {}

state_result primary_expression_state::process_content(
	parser& p, const lex::token& token) {
	using namespace lex::tokens;

	if (token.is<constant_value_token>() || token.is<true_token>() ||
		token.is<false_token>() || token.is<null_token>() ||
		token.is<undefined_token>() || token.is<regex_token>()) {
		return state_result::complete(
			std::make_unique<ast::literal_expression_node>(token));
	}

	if (token.is<this_token>()) {
		return state_result::complete(
			std::make_unique<ast::this_expression_node>(token));
	}
	if (token.is<super_token>()) {
		return state_result::complete(
			std::make_unique<ast::super_expression_node>(token));
	}

	if (token.is<open_paren_token>()) {
		return state_result::push<paren_or_arrow_state>(token, ctx_);
	}
	if (token.is<open_bracket_token>()) {
		return state_result::push<array_literal_state>(token, ctx_);
	}
	if (token.is<open_brace_token>()) {
		return state_result::push<object_literal_state>(token, ctx_);
	}
	if (token.is<interpolated_string_start_token>()) {
		return state_result::push<template_literal_expression_state>(token,
																	 ctx_);
	}

	if (token.is<function_token>()) {
		return state_result::push<function_state>(token,
												  /*allow_anonymous=*/true);
	}
	if (token.is<class_token>()) {
		return state_result::push<class_state>(token,
											   /*allow_anonymous=*/true);
	}
	if (token.is<async_token>()) {
		return state_result::push<async_expression_dispatch_state>(token,
																   ctx_);
	}

	if (token.is<less_token>()) {
		// `<` at expression start: a generic arrow head or an angle
		// type assertion (JSX is the excluded .tsx flavor). The arrow
		// reading is speculative; its rollback re-reads as assertion.
		if (p.speculation_failed()) {
			p.clear_speculation_failure();
			return state_result::push<angle_expression_state>(
				token, ctx_, angle_expression_state::mode::assertion);
		}
		p.begin_speculation();
		return state_result::push<angle_expression_state>(
			token, ctx_, angle_expression_state::mode::arrow_speculation);
	}

	if (token.is<at_token>()) {
		// Decorated class expression (`const c = @dec class { }`).
		return state_result::push<decorated_class_state>(
			token, /*allow_export=*/false, /*allow_anonymous=*/true);
	}

	if (token.is<jsx_element_start_token>()) {
		// Only the .tsx lexer flavor produces this token; the `<`
		// ambiguity was already resolved there.
		return state_result::push<jsx_element_state>(token);
	}

	if (token.is<import_token>()) {
		// `import(...)` dynamic calls and `import.meta`.
		return state_result::push<import_expression_state>(token, ctx_);
	}

	if (detail::can_be_identifier(token)) {
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		return state_result::complete(
			std::make_unique<ast::identifier_expression_node>(
				std::move(normalized)));
	}

	throw expression_expected(token.location());
}

accept_result primary_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (child->node_kind() == ast::ast_node::kind::function_kind) {
		auto fn = std::unique_ptr<const ast::function_node>(
			static_cast<const ast::function_node*>(child.release()));
		return accept_result::complete(
			std::make_unique<ast::function_expression_node>(std::move(fn)));
	}
	if (child->node_kind() == ast::ast_node::kind::class_kind) {
		auto cls = std::unique_ptr<const ast::class_node>(
			static_cast<const ast::class_node*>(child.release()));
		return accept_result::complete(
			std::make_unique<ast::class_expression_node>(std::move(cls)));
	}
	return accept_result::complete(std::move(child));
}
