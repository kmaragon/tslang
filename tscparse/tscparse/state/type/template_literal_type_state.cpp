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

#include "template_literal_type_state.hpp"
#include <tsclex/tokens/interpolated_string_chunk_token.hpp>
#include <tsclex/tokens/interpolated_string_end_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/template_end_token.hpp>
#include <tsclex/tokens/template_start_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

template_literal_type_state::template_literal_type_state(lex::token start,
														 ast::type_context ctx)
	: node_(std::make_unique<ast::template_literal_type_node>(std::move(start))),
	  ctx_(ctx) {}

state_result template_literal_type_state::process(parser& /*p*/,
												   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::interpolated_string_chunk_token>()) {
		if (node_->spans_.empty() && !node_->head_) {
			node_->head_ = token;
		} else {
			node_->spans_.back().literal = token;
		}
		return state_result::stay();
	}

	if (token.is<lex::tokens::template_start_token>()) {
		pending_.template_start = token;
		span_open_ = true;
		return state_result::push<type_expression_state>(ctx_.nested());
	}

	if (token.is<lex::tokens::template_end_token>()) {
		if (span_open_) {
			pending_.template_end = token;
			node_->spans_.emplace_back(std::move(pending_));
			pending_ = {};
			span_open_ = false;
			return state_result::stay();
		}
	}

	if (token.is<lex::tokens::interpolated_string_end_token>()) {
		node_->end_ = token;
		return state_result::complete(std::move(node_));
	}

	throw expected_token(token.location(), "template literal part",
						 token->to_string());
}

accept_result template_literal_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	pending_.type = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::stay();
}
