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

#include "jsx_element_state.hpp"
#include <tsclex/tokens/jsx_attribute_name_token.hpp>
#include <tsclex/tokens/jsx_attribute_value_end_token.hpp>
#include <tsclex/tokens/jsx_attribute_value_start_token.hpp>
#include <tsclex/tokens/jsx_attribute_value_token.hpp>
#include <tsclex/tokens/jsx_element_close_token.hpp>
#include <tsclex/tokens/jsx_element_end_token.hpp>
#include <tsclex/tokens/jsx_element_start_token.hpp>
#include <tsclex/tokens/jsx_self_closing_token.hpp>
#include <tsclex/tokens/jsx_text_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/template_end_token.hpp>
#include <tsclex/tokens/template_start_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "assignment_expression_state.hpp"
#include "expression_state.hpp"

using namespace tscc::parse::state;

jsx_element_state::jsx_element_state(lex::token start)
	: node_(std::make_unique<ast::jsx_element_expression_node>(
		  std::move(start))) {}

state_result jsx_element_state::process(parser& /*p*/,
										const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!in_children_) {
		// --- attribute list ---
		if (spread_pending_) {
			// After the `{` of a spread attribute.
			if (token.is<lex::tokens::triple_dot_token>() &&
				!node_->attributes_.back().ellipsis) {
				node_->attributes_.back().ellipsis = token;
				attribute_expression_pushed_ = true;
				return state_result::push<assignment_expression_state>();
			}
			throw expected_token(token.location(), "'...'",
								 token->to_string());
		}
		if (token.is<lex::tokens::jsx_attribute_name_token>()) {
			auto& attribute = node_->attributes_.emplace_back();
			attribute.name = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::jsx_attribute_value_token>()) {
			node_->attributes_.back().value = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::jsx_attribute_value_start_token>()) {
			node_->attributes_.back().value_open = token;
			attribute_expression_pushed_ = true;
			return state_result::push<assignment_expression_state>();
		}
		if (token.is<lex::tokens::jsx_attribute_value_end_token>()) {
			node_->attributes_.back().value_close = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::template_start_token>()) {
			// A spread attribute (`{...props}`).
			auto& attribute = node_->attributes_.emplace_back();
			attribute.value_open = token;
			spread_pending_ = true;
			return state_result::stay();
		}
		if (token.is<lex::tokens::template_end_token>()) {
			// Closes a spread attribute expression.
			node_->attributes_.back().value_close = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::jsx_self_closing_token>()) {
			node_->self_closing_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::jsx_element_end_token>()) {
			node_->end_ = token;
			in_children_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'>'", token->to_string());
	}

	// --- children ---
	if (child_expression_open_) {
		// Inside a `{ ... }` container; only its `}` arrives here (the
		// expression completed or the container is empty).
		if (token.is<lex::tokens::template_end_token>()) {
			node_->children_.back().expression_close = token;
			child_expression_open_ = false;
			child_expression_pushed_ = false;
			return state_result::stay();
		}
		if (!child_expression_pushed_) {
			child_expression_pushed_ = true;
			return state_result::push<expression_state>().reprocess();
		}
		throw expected_token(token.location(), "'}'", token->to_string());
	}

	if (token.is<lex::tokens::jsx_text_token>()) {
		auto& child = node_->children_.emplace_back();
		child.text = token;
		return state_result::stay();
	}
	if (token.is<lex::tokens::template_start_token>()) {
		auto& child = node_->children_.emplace_back();
		child.expression_open = token;
		child_expression_open_ = true;
		return state_result::stay();
	}
	if (token.is<lex::tokens::jsx_element_start_token>()) {
		nested_pushed_ = true;
		return state_result::push<jsx_element_state>(token);
	}
	if (token.is<lex::tokens::jsx_element_close_token>()) {
		// The lexer guarantees the tag matches (TS17008/TS17015).
		node_->close_ = token;
		return state_result::complete(std::move(node_));
	}
	throw expected_token(token.location(), "'</'", token->to_string());
}

accept_result jsx_element_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));

	if (nested_pushed_) {
		auto& entry = node_->children_.emplace_back();
		entry.element =
			std::unique_ptr<const ast::jsx_element_expression_node>(
				static_cast<const ast::jsx_element_expression_node*>(
					child.release()));
		nested_pushed_ = false;
		return accept_result::stay();
	}

	auto expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	if (attribute_expression_pushed_) {
		node_->attributes_.back().expression = std::move(expr);
		attribute_expression_pushed_ = false;
		spread_pending_ = false;
		return accept_result::stay();
	}
	node_->children_.back().expression = std::move(expr);
	return accept_result::stay();
}
