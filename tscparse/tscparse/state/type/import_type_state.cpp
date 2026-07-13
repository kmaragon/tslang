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

#include "import_type_state.hpp"
#include "../../error/import_assertions_deprecated.hpp"
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/with_token.hpp>
#include "../../error/expected_token.hpp"
#include "../import/import_attributes_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_argument_list_state.hpp"

using namespace tscc::parse::state;

namespace {

struct string_specifier_check {
	bool operator()(const tscc::lex::tokens::constant_value_token& cv) const {
		return cv.is_string();
	}
	bool operator()(const tscc::lex::tokens::basic_token&) const {
		return false;
	}
};

}  // namespace

import_type_state::import_type_state(const lex::token& import_keyword,
									 ast::type_context ctx)
	: ctx_(ctx),
	  node_(std::make_unique<ast::import_type_node>(lex::token{},
													import_keyword)) {}

import_type_state::import_type_state(const lex::token& typeof_keyword,
									 const lex::token& import_keyword,
									 ast::type_context ctx)
	: ctx_(ctx),
	  node_(std::make_unique<ast::import_type_node>(typeof_keyword,
													import_keyword)) {}

state_result import_type_state::process_content(parser& /*p*/,
												const lex::token& token) {
	if (!open_paren_seen_) {
		if (!token.is<lex::tokens::open_paren_token>()) {
			throw expected_token(token.location(), "'('", token->to_string());
		}
		open_paren_seen_ = true;
		node_->open_paren_ = token;
		return state_result::stay();
	}

	if (!specifier_seen_) {
		if (!token.visit(string_specifier_check{})) {
			throw expected_token(token.location(),
								 "module specifier (string literal)",
								 token->to_string());
		}
		specifier_seen_ = true;
		node_->specifier_ = token;
		return state_result::stay();
	}

	if (!close_paren_seen_) {
		if (token.is<lex::tokens::comma_token>() && !node_->comma_) {
			node_->comma_ = token;
			return state_result::push<import_type_attributes_state>(
				node_.get());
		}
		if (!token.is<lex::tokens::close_paren_token>()) {
			throw expected_token(token.location(), "')'", token->to_string());
		}
		close_paren_seen_ = true;
		node_->close_paren_ = token;
		return state_result::stay();
	}

	if (expect_segment_) {
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "identifier",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->qualifier_.segments_.emplace_back(std::move(normalized));
		expect_segment_ = false;
		return state_result::stay();
	}

	if (!type_args_done_) {
		if (token.is<lex::tokens::dot_token>()) {
			expect_segment_ = true;
			return state_result::stay();
		}

		if (token.is<lex::tokens::less_token>()) {
			type_args_done_ = true;
			node_->less_than_ = token;
			return state_result::push<type_argument_list_state>(
				&node_->type_arguments_, &node_->greater_than_, ctx_);
		}
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result import_type_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	if (!close_paren_seen_) {
		// import_type_attributes_state completed with nullptr after
		// populating the node directly; the `)` is still pending.
		return accept_result::stay();
	}
	// type_argument_list_state completes with nullptr after populating
	// the node's type arguments directly.
	return accept_result::complete(std::move(node_));
}

std::optional<state_result> import_type_state::on_eof() {
	// Complete unless still inside the parens or mid-qualifier
	// (`import("m").` with no following segment).
	if (close_paren_seen_ && !expect_segment_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

import_type_attributes_state::import_type_attributes_state(
	ast::import_type_node* node)
	: node_(node) {}

state_result import_type_attributes_state::process(parser& /*p*/,
												   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!open_brace_seen_) {
		if (!token.is<lex::tokens::open_brace_token>()) {
			throw expected_token(token.location(), "'{'", token->to_string());
		}
		open_brace_seen_ = true;
		node_->attributes_open_brace_ = token;
		return state_result::stay();
	}

	if (!keyword_seen_) {
		if (token.is<lex::tokens::assert_token>()) {
			// Import assertions were replaced by import attributes.
			throw import_assertions_deprecated(token.location());
		}
		if (!token.is<lex::tokens::with_token>()) {
			throw expected_token(token.location(), "'with'",
								 token->to_string());
		}
		keyword_seen_ = true;
		node_->attributes_keyword_ = token;
		return state_result::stay();
	}

	if (!colon_pushed_) {
		if (!token.is<lex::tokens::colon_token>()) {
			throw expected_token(token.location(), "':'", token->to_string());
		}
		colon_pushed_ = true;
		node_->attributes_colon_ = token;
		return state_result::push<import_attributes_state>(
			&node_->attributes_);
	}

	if (!token.is<lex::tokens::close_brace_token>()) {
		throw expected_token(token.location(), "'}'", token->to_string());
	}
	node_->attributes_close_brace_ = token;
	return state_result::complete(nullptr);
}

accept_result import_type_attributes_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	// import_attributes_state completes with nullptr after appending the
	// entries; the wrapper `}` is still pending.
	return accept_result::stay();
}
