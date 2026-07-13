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

#include "lhs_expression_state.hpp"
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/greater_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/interpolated_string_start_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/question_dot_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../ast/expression/call_expression_node.hpp"
#include "../../ast/expression/member_access_expression_node.hpp"
#include "../../ast/expression/non_null_expression_node.hpp"
#include "../../ast/expression/template_literal_expression_node.hpp"
#include "../../ast/expression/yield_expression_node.hpp"
#include "../../parser.hpp"
#include "../type/type_argument_list_state.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/invalid_meta_property.hpp"
#include "../../error/expression_expected.hpp"
#include "../../error/identifier_expected.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "assignment_expression_state.hpp"
#include "expression_state.hpp"
#include "primary_expression_state.hpp"
#include "template_literal_expression_state.hpp"

using namespace tscc::parse::state;

namespace {

/// Microsoft's canFollowTypeArgumentsInExpression: `(` and template
/// heads always commit; `<`/`>`/`+`/`-` always re-read as comparisons;
/// otherwise anything that cannot start an expression commits (an
/// instantiation expression).
bool can_follow_type_arguments(const tscc::lex::token& token) {
	if (token.is<tscc::lex::tokens::open_paren_token>() ||
		token.is<tscc::lex::tokens::interpolated_string_start_token>()) {
		return true;
	}
	if (token.is<tscc::lex::tokens::less_token>() ||
		token.is<tscc::lex::tokens::greater_token>() ||
		token.is<tscc::lex::tokens::plus_token>() ||
		token.is<tscc::lex::tokens::minus_token>()) {
		return false;
	}
	return !detail::is_start_of_expression(token);
}

}  // namespace

lhs_expression_state::lhs_expression_state(ast::expression_context ctx,
										   bool for_new)
	: ctx_(ctx), for_new_(for_new) {}

lhs_expression_state::lhs_expression_state(
	std::unique_ptr<const ast::expression_node> seed,
	ast::expression_context ctx)
	: ctx_(ctx), base_(std::move(seed)), init_done_(true) {}

state_result lhs_expression_state::process_content(parser& p,
													const lex::token& token) {
	if (type_args_done_) {
		// The follow token decides the speculative type-argument
		// reading before any other chain handling sees it.
		type_args_done_ = false;
		if (can_follow_type_arguments(token)) {
			p.commit_speculation();
			base_ = std::make_unique<ast::instantiation_expression_node>(
				std::move(base_), std::move(type_args_less_),
				std::move(type_args_), std::move(type_args_greater_));
			type_args_less_ = lex::token{};
			type_args_greater_ = lex::token{};
			type_args_.clear();
			return state_result::stay().reprocess();
		}
		// Not a call after all — replay everything from the `<`.
		type_args_.clear();
		type_args_less_ = lex::token{};
		type_args_greater_ = lex::token{};
		p.abort_speculation();
		return state_result::stay().reprocess();
	}

	if (!init_done_) {
		init_done_ = true;
		if (token.is<lex::tokens::new_token>()) {
			// The next token picks `new.target` vs a construct callee.
			new_ = token;
			new_pending_ = true;
			return state_result::stay();
		}
		return state_result::push<primary_expression_state>(ctx_).reprocess();
	}

	if (new_pending_) {
		new_pending_ = false;
		if (token.is<lex::tokens::dot_token>()) {
			meta_dot_ = token;
			expecting_meta_name_ = true;
			return state_result::stay();
		}
		new_callee_pending_ = true;
		return state_result::push<lhs_expression_state>(ctx_, /*for_new=*/true)
			.reprocess();
	}

	if (expecting_meta_name_) {
		expecting_meta_name_ = false;
		if (detail::can_be_identifier(token) &&
			token->to_string() == "target") {
			base_ = std::make_unique<ast::meta_property_node>(
				std::move(new_), std::move(meta_dot_), token);
			new_ = lex::token{};
			return state_result::stay();
		}
		throw invalid_meta_property(token.location(), token->to_string(),
									"new", "target");
	}

	if (pending_name_) {
		// After `.` / `?.`: `?.[` and `?.(` divert to element access
		// and call; otherwise any name-like token (keywords included)
		// is the property name.
		if (accessor_.is<lex::tokens::question_dot_token>()) {
			if (token.is<lex::tokens::open_bracket_token>()) {
				question_dot_ = std::move(accessor_);
				accessor_ = lex::token{};
				pending_name_ = false;
				open_bracket_ = token;
				return state_result::push<expression_state>(ctx_.nested());
			}
			if (token.is<lex::tokens::open_paren_token>()) {
				question_dot_ = std::move(accessor_);
				accessor_ = lex::token{};
				pending_name_ = false;
				open_paren_ = token;
				args_pending_ = true;
				return state_result::push<arguments_state>(&args_,
														   &close_paren_,
														   ctx_);
			}
		}
		if (detail::can_be_property_name(token) ||
			detail::is_private_identifier(token)) {
			base_ = std::make_unique<ast::member_access_expression_node>(
				std::move(base_), std::move(accessor_), token);
			pending_name_ = false;
			return state_result::stay();
		}
		throw identifier_expected(token.location());
	}

	if (pending_index_close_) {
		if (token.is<lex::tokens::close_bracket_token>()) {
			base_ = std::make_unique<ast::element_access_expression_node>(
				std::move(base_), std::move(question_dot_),
				std::move(open_bracket_), std::move(index_), token);
			pending_index_close_ = false;
			return state_result::stay();
		}
		throw expected_token(token.location(), "']'", token->to_string());
	}

	if (new_callee_pending_) {
		// The inner for_new chain has delivered the callee; parens here
		// are the constructor arguments.
		if (token.is<lex::tokens::open_paren_token>()) {
			open_paren_ = token;
			args_pending_ = true;
			return state_result::push<arguments_state>(&args_, &close_paren_,
													   ctx_);
		}
		base_ = std::make_unique<ast::new_expression_node>(std::move(new_),
														   std::move(base_));
		new_callee_pending_ = false;
		return state_result::stay().reprocess();
	}

	if (token.is<lex::tokens::dot_token>() ||
		token.is<lex::tokens::question_dot_token>()) {
		accessor_ = token;
		pending_name_ = true;
		return state_result::stay();
	}

	if (token.is<lex::tokens::open_bracket_token>()) {
		open_bracket_ = token;
		return state_result::push<expression_state>(ctx_.nested());
	}

	if (token.is<lex::tokens::open_paren_token>()) {
		if (for_new_) {
			// The argument list binds to the enclosing `new`.
			auto* raw = const_cast<ast::expression_node*>(base_.release());
			return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
				.reprocess();
		}
		open_paren_ = token;
		args_pending_ = true;
		return state_result::push<arguments_state>(&args_, &close_paren_,
												   ctx_);
	}

	if (token.is<lex::tokens::exclamation_token>() &&
		!p.newline_before_current()) {
		base_ = std::make_unique<ast::non_null_expression_node>(
			std::move(base_), token);
		return state_result::stay();
	}

	if (token.is<lex::tokens::interpolated_string_start_token>()) {
		tagged_pending_ = true;
		return state_result::push<template_literal_expression_state>(token,
																	 ctx_);
	}

	if (token.is<lex::tokens::less_token>()) {
		if (p.speculation_failed()) {
			// The replay after a failed type-argument speculation: the
			// `<` is a comparison; the binary level takes it.
			p.clear_speculation_failure();
		} else {
			// Speculative call type arguments (`f<T>(x)`); nests freely
			// inside enclosing speculations.
			p.begin_speculation();
			type_args_less_ = token;
			type_args_pending_ = true;
			return state_result::push<type_argument_list_state>(
				&type_args_, &type_args_greater_, ast::type_context{});
		}
	}

	auto* raw = const_cast<ast::expression_node*>(base_.release());
	return state_result::complete(std::unique_ptr<ast::ast_node>(raw))
		.reprocess();
}

accept_result lhs_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (type_args_pending_ && !child) {
		// type_argument_list_state wrote through the member pointers;
		// the next token decides commit vs replay.
		type_args_pending_ = false;
		type_args_done_ = true;
		return accept_result::stay();
	}

	if (args_pending_) {
		// arguments_state completes with nullptr once `)` is consumed.
		if (new_callee_pending_) {
			base_ = std::make_unique<ast::new_expression_node>(
				std::move(new_), std::move(base_), std::move(open_paren_),
				std::move(args_), std::move(close_paren_));
			new_callee_pending_ = false;
		} else {
			base_ = std::make_unique<ast::call_expression_node>(
				std::move(base_), std::move(question_dot_),
				std::move(open_paren_), std::move(args_),
				std::move(close_paren_));
		}
		args_.clear();
		args_pending_ = false;
		return accept_result::stay();
	}

	if (tagged_pending_) {
		auto tmpl =
			std::unique_ptr<const ast::template_literal_expression_node>(
				static_cast<const ast::template_literal_expression_node*>(
					child.release()));
		base_ = std::make_unique<ast::tagged_template_expression_node>(
			std::move(base_), std::move(tmpl));
		tagged_pending_ = false;
		return accept_result::stay();
	}

	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (open_bracket_ && !index_) {
		index_ = std::move(expr);
		pending_index_close_ = true;
		return accept_result::stay();
	}

	// Primary base, or the callee from an inner for_new chain.
	base_ = std::move(expr);
	return accept_result::stay();
}

std::optional<state_result> lhs_expression_state::on_eof() {
	if (type_args_done_ && base_) {
		// `const g = f<T>` at end of input — a valid instantiation
		// expression (EOF cannot start an expression).
		auto instantiation =
			std::make_unique<ast::instantiation_expression_node>(
				std::move(base_), std::move(type_args_less_),
				std::move(type_args_), std::move(type_args_greater_));
		return state_result::complete(std::move(instantiation));
	}
	if (base_ && !pending_name_ && !pending_index_close_ && !args_pending_ &&
		!new_callee_pending_) {
		auto* raw = const_cast<ast::expression_node*>(base_.release());
		return state_result::complete(std::unique_ptr<ast::ast_node>(raw));
	}
	if (new_callee_pending_ && base_) {
		return state_result::complete(
			std::make_unique<ast::new_expression_node>(std::move(new_),
													   std::move(base_)));
	}
	return std::nullopt;
}

arguments_state::arguments_state(
	std::vector<std::unique_ptr<const ast::expression_node>>* into,
	lex::token* close_paren, ast::expression_context ctx)
	: into_(into), close_paren_(close_paren), ctx_(ctx.nested()) {}

state_result arguments_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::close_paren_token>()) {
		*close_paren_ = token;
		return state_result::complete(nullptr);
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (!arg_filled_) {
			throw expression_expected(token.location());
		}
		arg_filled_ = false;
		return state_result::stay();
	}

	if (token.is<lex::tokens::triple_dot_token>()) {
		ellipsis_ = token;
		return state_result::push<assignment_expression_state>(ctx_);
	}

	return state_result::push<assignment_expression_state>(ctx_).reprocess();
}

accept_result arguments_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	if (ellipsis_) {
		expr = std::make_unique<ast::spread_element_expression_node>(
			std::move(ellipsis_), std::move(expr));
		ellipsis_ = lex::token{};
	}
	into_->emplace_back(std::move(expr));
	arg_filled_ = true;
	return accept_result::stay();
}
