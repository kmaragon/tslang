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

#include "binding_pattern_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../error/destructuring_pattern_expected.hpp"
#include "../error/expected_token.hpp"
#include "../error/identifier_expected.hpp"
#include "../parser.hpp"
#include "expression/assignment_expression_state.hpp"
#include "state_result.hpp"
#include "token_helpers.hpp"

using namespace tscc::parse::state;

binding_pattern_state::binding_pattern_state(const lex::token& open)
	: node_(std::make_unique<ast::binding_pattern>(
		  open.is<lex::tokens::open_brace_token>()
			  ? ast::binding_pattern::kind::object
			  : ast::binding_pattern::kind::array,
		  open)) {}

void binding_pattern_state::finish_target(
	ast::binding_target target, const lex::source_location& location) {
	auto& element = node_->elements_.emplace_back();
	element.ellipsis = std::move(pending_ellipsis_);
	pending_ellipsis_ = lex::token{};
	element.name = std::move(pending_name_);
	pending_name_.reset();
	element.colon = std::move(pending_colon_);
	pending_colon_ = lex::token{};
	if (element.ellipsis) {
		rest_location_ = location;
	}
	element.target.emplace(std::move(target));
	expecting_target_ = false;
	element_tail_ = true;
}

state_result binding_pattern_state::process(parser& p,
											const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	const bool at_close =
		is_object() ? token.is<lex::tokens::close_brace_token>()
					: token.is<lex::tokens::close_bracket_token>();

	// --- computed name scratch (`[expr]:` in object patterns) ---
	if (open_bracket_) {
		if (computed_name_expression_) {
			if (token.is<lex::tokens::close_bracket_token>()) {
				pending_name_.emplace(ast::computed_property_name{
					std::move(open_bracket_),
					std::move(computed_name_expression_), token});
				open_bracket_ = lex::token{};
				computed_expression_pushed_ = false;
				return state_result::stay();
			}
			throw expected_token(token.location(), "']'", token->to_string());
		}
		if (!computed_expression_pushed_) {
			computed_expression_pushed_ = true;
			return state_result::push<assignment_expression_state>()
				.reprocess();
		}
		throw expected_token(token.location(), "']'", token->to_string());
	}

	// --- a comma followed the rest element ---
	if (after_rest_comma_) {
		// Grammar errors, not parse failures: the pattern still parses
		// (Microsoft defers these through speculative reads).
		if (at_close) {
			p.report_grammar_error(std::make_exception_ptr(
				rest_may_not_have_trailing_comma(*after_rest_comma_)));
		} else {
			p.report_grammar_error(std::make_exception_ptr(
				rest_element_must_be_last(*rest_location_)));
		}
		after_rest_comma_.reset();
		rest_location_.reset();
		// Continue parsing with this token as usual.
	}

	// --- target position (after `name:` or `...`) ---
	if (expecting_target_) {
		if (token.is<lex::tokens::open_brace_token>() ||
			token.is<lex::tokens::open_bracket_token>()) {
			// An object rest binds an identifier only.
			if (pending_ellipsis_ && is_object()) {
				throw identifier_expected(token.location());
			}
			nested_pushed_ = true;
			return state_result::push<binding_pattern_state>(token);
		}
		if (detail::can_be_identifier(token)) {
			lex::token name = token;
			detail::normalize_identifier(name);
			finish_target(ast::binding_target{std::move(name)},
						  token.location());
			return state_result::stay();
		}
		throw identifier_expected(token.location());
	}

	// --- optional default after a target ---
	if (element_tail_) {
		if (token.is<lex::tokens::eq_token>()) {
			auto& element = node_->elements_.back();
			if (element.ellipsis) {
				// Grammar error; the default still parses.
				p.report_grammar_error(std::make_exception_ptr(
					rest_element_cannot_have_initializer(token.location())));
			}
			element.eq = token;
			initializer_pushed_ = true;
			return state_result::push<assignment_expression_state>();
		}
		element_tail_ = false;
		filled_ = true;
		// Fall through to separator handling with this token.
	}

	// --- object member name awaiting `:`, default, or shorthand end ---
	if (pending_name_) {
		if (token.is<lex::tokens::colon_token>()) {
			pending_colon_ = token;
			expecting_target_ = true;
			return state_result::stay();
		}
		if (token.is<lex::tokens::eq_token>() ||
			token.is<lex::tokens::comma_token>() || at_close) {
			// Shorthand — the name must be identifier-legal to double as
			// the bound target.
			if (pending_name_->is_computed() ||
				!detail::can_be_identifier(pending_name_->token())) {
				throw expected_token(token.location(), "':'",
									 token->to_string());
			}
			lex::token name = pending_name_->token();
			detail::normalize_identifier(name);
			const auto location = name.location();
			pending_name_.reset();
			finish_target(ast::binding_target{std::move(name)}, location);
			return state_result::stay().reprocess();
		}
		throw expected_token(token.location(), "','", token->to_string());
	}

	// --- separators and close ---
	if (at_close) {
		node_->close_ = token;
		return state_result::complete(std::move(node_));
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (filled_) {
			filled_ = false;
			if (node_->elements_.back().ellipsis) {
				after_rest_comma_ = token.location();
			}
			return state_result::stay();
		}
		if (is_object()) {
			throw property_destructuring_pattern_expected(token.location());
		}
		// An array elision binds nothing but occupies an index.
		node_->elements_.emplace_back();
		return state_result::stay();
	}

	if (filled_) {
		throw expected_token(token.location(), "','", token->to_string());
	}

	// --- element start ---
	if (token.is<lex::tokens::triple_dot_token>()) {
		pending_ellipsis_ = token;
		expecting_target_ = true;
		return state_result::stay();
	}

	if (is_object()) {
		if (token.is<lex::tokens::open_bracket_token>()) {
			open_bracket_ = token;
			return state_result::stay();
		}
		if (detail::can_be_property_name(token) ||
			token.is<lex::tokens::constant_value_token>()) {
			pending_name_.emplace(token);
			return state_result::stay();
		}
		throw property_destructuring_pattern_expected(token.location());
	}

	if (token.is<lex::tokens::open_brace_token>() ||
		token.is<lex::tokens::open_bracket_token>()) {
		nested_pushed_ = true;
		return state_result::push<binding_pattern_state>(token);
	}
	if (detail::can_be_identifier(token)) {
		lex::token name = token;
		detail::normalize_identifier(name);
		finish_target(ast::binding_target{std::move(name)}, token.location());
		return state_result::stay();
	}
	throw array_element_destructuring_pattern_expected(token.location());
}

accept_result binding_pattern_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));

	if (open_bracket_ && computed_expression_pushed_) {
		// The bracketed name expression; its `]` arrives next.
		computed_name_expression_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}

	if (nested_pushed_) {
		nested_pushed_ = false;
		auto nested = std::unique_ptr<const ast::binding_pattern>(
			static_cast<const ast::binding_pattern*>(child.release()));
		const auto location = nested->open_.location();
		finish_target(ast::binding_target{std::move(nested)}, location);
		return accept_result::stay();
	}

	node_->elements_.back().initializer =
		std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
	initializer_pushed_ = false;
	element_tail_ = false;
	filled_ = true;
	return accept_result::stay();
}
