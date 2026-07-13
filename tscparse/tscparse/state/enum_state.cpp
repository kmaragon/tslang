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

#include "enum_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include "../error/expected_token.hpp"
#include "../error/identifier_expected.hpp"
#include "expression/assignment_expression_state.hpp"
#include "state_result.hpp"
#include "token_helpers.hpp"

using namespace tscc::parse::state;

enum_state::enum_state(lex::token const_keyword, lex::token enum_keyword)
	: node_(std::make_unique<ast::enum_node>(std::move(const_keyword),
											 std::move(enum_keyword))) {}

state_result enum_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!name_done_) {
		if (detail::can_be_identifier(token)) {
			lex::token name = token;
			detail::normalize_identifier(name);
			node_->name_ = std::move(name);
			name_done_ = true;
			return state_result::stay();
		}
		throw identifier_expected(token.location());
	}

	if (!body_open_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			node_->open_brace_ = token;
			body_open_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	if (member_open_) {
		if (token.is<lex::tokens::eq_token>()) {
			node_->members_.back().eq = token;
			initializer_pushed_ = true;
			return state_result::push<assignment_expression_state>(
				ast::expression_context{});
		}
		member_open_ = false;
		// Fall through to the list handling with this token.
	}

	if (token.is<lex::tokens::comma_token>()) {
		return state_result::stay();
	}
	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	// Member start: identifier, keyword, or string literal.
	if (detail::can_be_property_name(token) ||
		token.is<lex::tokens::constant_value_token>()) {
		auto& member = node_->members_.emplace_back();
		member.name = token;
		member_open_ = true;
		return state_result::stay();
	}

	throw identifier_expected(token.location());
}

accept_result enum_state::accept_child(std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));
	node_->members_.back().initializer =
		std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
	initializer_pushed_ = false;
	return accept_result::stay();
}
