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

#include "interface_state.hpp"
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/implements_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include "../error/expected_token.hpp"
#include "../error/extends_clause_already_seen.hpp"
#include "../error/interface_cannot_have_implements.hpp"
#include "state_result.hpp"
#include "token_helpers.hpp"
#include "type/type_object_state.hpp"
#include "type/type_parameter_list_state.hpp"
#include "type/type_reference_state.hpp"

using namespace tscc::parse::state;

interface_state::interface_state(lex::token interface_keyword)
	: node_(std::make_unique<ast::interface_node>(
		  std::move(interface_keyword))) {}

interface_state::interface_state(lex::token declare_keyword,
								 lex::token interface_keyword)
	: node_(std::make_unique<ast::interface_node>(
		  std::move(interface_keyword))) {
	node_->declare_keyword_ = std::move(declare_keyword);
}

state_result interface_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!name_done_) {
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "identifier",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->name_ = std::move(normalized);
		name_done_ = true;
		return state_result::stay();
	}

	if (!type_params_done_) {
		type_params_done_ = true;
		if (token.is<lex::tokens::less_token>()) {
			node_->less_than_ = token;
			return state_result::push<type_parameter_list_state>(
				&node_->type_parameters_, &node_->greater_than_);
		}
	}

	if (token.is<lex::tokens::extends_token>()) {
		if (node_->extends_keyword_) {
			throw extends_clause_already_seen(token.location());
		}
		node_->extends_keyword_ = token;
		heritage_entry_pending_ = true;
		return state_result::push<type_reference_state>(ast::type_context{});
	}

	if (token.is<lex::tokens::comma_token>() && !node_->heritage_.empty()) {
		heritage_entry_pending_ = true;
		return state_result::push<type_reference_state>(ast::type_context{});
	}

	if (token.is<lex::tokens::implements_token>()) {
		throw interface_cannot_have_implements(token.location());
	}

	if (token.is<lex::tokens::open_brace_token>()) {
		body_pushed_ = true;
		// Interface bodies never take the mapped type path (TS1169).
		return state_result::push<type_object_state>(
			token, ast::type_context{}, /*allow_mapped=*/false);
	}

	throw expected_token(token.location(), "'{'", token->to_string());
}

accept_result interface_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		// type_parameter_list_state completes with nullptr after storing
		// params directly on the node.
		return accept_result::stay();
	}

	child = node_->adopt_child(std::move(child));

	if (heritage_entry_pending_) {
		heritage_entry_pending_ = false;
		node_->heritage_.emplace_back(
			std::unique_ptr<const ast::type_reference_node>(
				static_cast<const ast::type_reference_node*>(
					child.release())));
		return accept_result::stay();
	}

	node_->body_ = std::unique_ptr<const ast::object_type_node>(
		static_cast<const ast::object_type_node*>(child.release()));
	return accept_result::complete(std::move(node_));
}
