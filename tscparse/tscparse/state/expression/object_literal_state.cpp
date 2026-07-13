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

#include "object_literal_state.hpp"
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/get_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/set_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../error/property_or_signature_expected.hpp"
#include "../class_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "assignment_expression_state.hpp"

using namespace tscc::parse::state;

namespace {

bool can_be_member_name(const tscc::lex::token& token) {
	return tscc::parse::state::detail::can_be_property_name(token) ||
		   tscc::parse::state::detail::is_private_identifier(token) ||
		   token.is<tscc::lex::tokens::constant_value_token>();
}

}  // namespace

object_literal_state::object_literal_state(lex::token open_brace,
										   ast::expression_context ctx)
	: node_(std::make_unique<ast::object_literal_expression_node>(
		  std::move(open_brace))),
	  ctx_(ctx.nested()) {}

state_result object_literal_state::begin_method() {
	method_ = std::make_unique<ast::class_method_node>(
		/*is_constructor=*/false);
	if (async_keyword_) {
		method_->modifiers_.emplace_back(std::move(async_keyword_));
		async_keyword_ = lex::token{};
	}
	method_->asterisk_ = std::move(asterisk_);
	asterisk_ = lex::token{};
	method_->name_ = std::move(pending_name_);
	pending_name_.reset();
	tail_pushed_ = true;
	return state_result::push<class_method_tail_state>(method_.get(),
													   /*require_body=*/true)
		.reprocess();
}

state_result object_literal_state::begin_accessor(const lex::token& first) {
	accessor_node_ = std::make_unique<ast::class_accessor_node>(
		std::move(accessor_keyword_));
	accessor_keyword_ = lex::token{};
	if (first.is<lex::tokens::open_bracket_token>()) {
		open_bracket_ = first;
		return state_result::stay();
	}
	accessor_node_->name_.emplace(first);
	return state_result::stay();
}

state_result object_literal_state::process(parser& /*p*/,
											const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	// --- computed name scratch (`[expr]`) ---
	if (open_bracket_) {
		if (computed_name_expression_) {
			if (token.is<lex::tokens::close_bracket_token>()) {
				auto computed = ast::computed_property_name{
					std::move(open_bracket_),
					std::move(computed_name_expression_), token};
				open_bracket_ = lex::token{};
				computed_expression_pushed_ = false;
				if (accessor_node_) {
					accessor_node_->name_.emplace(std::move(computed));
				} else {
					pending_name_.emplace(std::move(computed));
				}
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

	// --- accessor: name then the shared tail ---
	if (accessor_node_) {
		if (!accessor_node_->name_) {
			if (token.is<lex::tokens::open_bracket_token>()) {
				open_bracket_ = token;
				return state_result::stay();
			}
			if (can_be_member_name(token)) {
				accessor_node_->name_.emplace(token);
				return state_result::stay();
			}
			throw property_or_signature_expected(token.location());
		}
		if (!tail_pushed_) {
			tail_pushed_ = true;
			return state_result::push<class_accessor_tail_state>(
					   accessor_node_.get(), /*require_body=*/true)
				.reprocess();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	// --- get/set resolution: accessor, or a member simply so named ---
	if (accessor_keyword_) {
		if (can_be_member_name(token) ||
			token.is<lex::tokens::open_bracket_token>()) {
			return begin_accessor(token);
		}
		lex::token name = std::move(accessor_keyword_);
		accessor_keyword_ = lex::token{};
		pending_name_.emplace(std::move(name));
		return state_result::stay().reprocess();
	}

	// --- async resolution: method modifier, or a member named async ---
	if (async_keyword_ && !pending_name_ && !asterisk_) {
		if (token.is<lex::tokens::asterisk_token>()) {
			asterisk_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::open_bracket_token>()) {
			open_bracket_ = token;
			return state_result::stay();
		}
		if (can_be_member_name(token)) {
			pending_name_.emplace(token);
			return state_result::stay();
		}
		// `async` was the member name (`{ async: 1 }`, `{ async() {} }`).
		lex::token name = std::move(async_keyword_);
		async_keyword_ = lex::token{};
		pending_name_.emplace(std::move(name));
		return state_result::stay().reprocess();
	}

	// --- member tail after a name ---
	if (pending_name_) {
		if (token.is<lex::tokens::open_paren_token>() ||
			token.is<lex::tokens::less_token>()) {
			return begin_method();
		}
		if (token.is<lex::tokens::colon_token>()) {
			pending_colon_ = token;
			value_pushed_ = true;
			return state_result::push<assignment_expression_state>(ctx_);
		}
		if (token.is<lex::tokens::eq_token>()) {
			// Shorthand cover initializer — only meaningful when the
			// literal re-reads as a destructuring pattern.
			pending_eq_ = token;
			initializer_pushed_ = true;
			return state_result::push<assignment_expression_state>(ctx_);
		}
		if (token.is<lex::tokens::comma_token>() ||
			token.is<lex::tokens::close_brace_token>()) {
			// Shorthand — computed names cannot be shorthands, and the
			// name must be identifier-legal.
			if (pending_name_->is_computed() ||
				!detail::can_be_identifier(pending_name_->token())) {
				throw expected_token(token.location(), "':'",
									 token->to_string());
			}
			auto& member = node_->members_.emplace_back();
			lex::token name = pending_name_->token();
			detail::normalize_identifier(name);
			member.name.emplace(std::move(name));
			pending_name_.reset();
			member_filled_ = true;
			return state_result::stay().reprocess();
		}
		throw expected_token(token.location(), "':'", token->to_string());
	}

	// --- member list framing ---
	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (!member_filled_) {
			throw property_or_signature_expected(token.location());
		}
		member_filled_ = false;
		return state_result::stay();
	}

	if (token.is<lex::tokens::semicolon_token>()) {
		// Object literals separate with commas only.
		throw expected_token(token.location(), "','", token->to_string());
	}

	// --- member start ---
	if (token.is<lex::tokens::triple_dot_token>()) {
		pending_ellipsis_ = token;
		value_pushed_ = true;
		return state_result::push<assignment_expression_state>(ctx_);
	}

	if (token.is<lex::tokens::asterisk_token>()) {
		asterisk_ = token;
		return state_result::stay();
	}

	if ((token.is<lex::tokens::get_token>() ||
		 token.is<lex::tokens::set_token>()) &&
		!asterisk_) {
		accessor_keyword_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::async_token>() && !asterisk_) {
		async_keyword_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::open_bracket_token>()) {
		open_bracket_ = token;
		return state_result::stay();
	}

	if (can_be_member_name(token)) {
		pending_name_.emplace(token);
		return state_result::stay();
	}

	throw property_or_signature_expected(token.location());
}

accept_result object_literal_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (open_bracket_ && computed_expression_pushed_) {
		// The bracketed expression; the `]` arrives next via reprocess.
		computed_name_expression_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}

	if (tail_pushed_) {
		auto& member = node_->members_.emplace_back();
		if (method_) {
			member.member = std::move(method_);
		} else {
			member.member = std::move(accessor_node_);
		}
		tail_pushed_ = false;
		member_filled_ = true;
		return accept_result::stay();
	}

	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));

	if (pending_ellipsis_) {
		auto& member = node_->members_.emplace_back();
		member.ellipsis = std::move(pending_ellipsis_);
		member.value = std::move(expr);
		pending_ellipsis_ = lex::token{};
		value_pushed_ = false;
		member_filled_ = true;
		return accept_result::stay();
	}

	auto& member = node_->members_.emplace_back();
	member.name = std::move(pending_name_);
	pending_name_.reset();
	if (initializer_pushed_) {
		member.eq = std::move(pending_eq_);
		member.initializer = std::move(expr);
		initializer_pushed_ = false;
	} else {
		member.colon = std::move(pending_colon_);
		member.value = std::move(expr);
		value_pushed_ = false;
	}
	pending_eq_ = lex::token{};
	pending_colon_ = lex::token{};
	member_filled_ = true;
	return accept_result::stay();
}
