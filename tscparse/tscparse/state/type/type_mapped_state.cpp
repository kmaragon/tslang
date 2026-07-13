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

#include "type_mapped_state.hpp"
#include <stdexcept>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/identifier_expected.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

type_mapped_state::type_mapped_state(lex::token readonly_sign,
									 lex::token readonly_token,
									 ast::type_context ctx)
	: node_(std::make_unique<ast::mapped_type_node>()), ctx_(ctx.nested()) {
	node_->readonly_sign_ = std::move(readonly_sign);
	node_->readonly_ = std::move(readonly_token);
}

type_mapped_state::type_mapped_state(lex::token readonly_token,
									 lex::token open_bracket,
									 lex::token key_name, lex::token in_token,
									 ast::type_context ctx)
	: node_(std::make_unique<ast::mapped_type_node>()),
	  ctx_(ctx.nested()),
	  head_done_(true) {
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
	node_->open_bracket_ = std::move(open_bracket);
	node_->key_name_ = std::move(key_name);
	node_->in_ = std::move(in_token);
}

state_result type_mapped_state::process(parser& /*p*/,
										const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		if (head_done_) {
			return state_result::push<mapped_constraint_state>(this)
				.reprocess();
		}
		return state_result::push<mapped_open_bracket_state>(this).reprocess();
	}

	throw std::logic_error(
		"type_mapped_state received unexpected token after chain completion");
}

accept_result type_mapped_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(std::move(node_));
}

mapped_open_bracket_state::mapped_open_bracket_state(type_mapped_state* coord)
	: coord_(coord) {}

state_result mapped_open_bracket_state::process(parser& /*p*/,
												const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::open_bracket_token>()) {
		coord_->node_->open_bracket_ = token;
		return state_result::push<mapped_key_state>(coord_);
	}
	throw expected_token(token.location(), "'['", token->to_string());
}

accept_result mapped_open_bracket_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

mapped_key_state::mapped_key_state(type_mapped_state* coord) : coord_(coord) {}

state_result mapped_key_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (detail::can_be_identifier(token)) {
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		coord_->node_->key_name_ = std::move(normalized);
		return state_result::push<mapped_in_state>(coord_);
	}
	throw identifier_expected(token.location());
}

accept_result mapped_key_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

mapped_in_state::mapped_in_state(type_mapped_state* coord) : coord_(coord) {}

state_result mapped_in_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::in_token>()) {
		coord_->node_->in_ = token;
		return state_result::push<mapped_constraint_state>(coord_);
	}
	throw expected_token(token.location(), "'in'", token->to_string());
}

accept_result mapped_in_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

mapped_constraint_state::mapped_constraint_state(type_mapped_state* coord)
	: coord_(coord) {}

state_result mapped_constraint_state::process(parser& /*p*/,
											  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!type_done_) {
		return state_result::push<type_expression_state>(coord_->ctx())
			.reprocess();
	}

	if (token.is<lex::tokens::as_token>()) {
		coord_->node_->as_ = token;
		return state_result::push<mapped_name_type_state>(coord_);
	}
	if (token.is<lex::tokens::close_bracket_token>()) {
		coord_->node_->close_bracket_ = token;
		return state_result::push<mapped_suffix_state>(coord_);
	}
	throw expected_token(token.location(), "']'", token->to_string());
}

accept_result mapped_constraint_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!type_done_) {
		coord_->node_->constraint_ =
			std::unique_ptr<const ast::type_definition>(
				static_cast<const ast::type_definition*>(child.release()));
		type_done_ = true;
		return accept_result::stay();
	}
	return accept_result::complete(nullptr);
}

mapped_name_type_state::mapped_name_type_state(type_mapped_state* coord)
	: coord_(coord) {}

state_result mapped_name_type_state::process(parser& /*p*/,
											 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!type_done_) {
		return state_result::push<type_expression_state>(coord_->ctx())
			.reprocess();
	}

	if (token.is<lex::tokens::close_bracket_token>()) {
		coord_->node_->close_bracket_ = token;
		return state_result::push<mapped_suffix_state>(coord_);
	}
	throw expected_token(token.location(), "']'", token->to_string());
}

accept_result mapped_name_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!type_done_) {
		coord_->node_->name_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		type_done_ = true;
		return accept_result::stay();
	}
	return accept_result::complete(nullptr);
}

mapped_suffix_state::mapped_suffix_state(type_mapped_state* coord)
	: coord_(coord) {}

state_result mapped_suffix_state::process(parser& /*p*/,
										  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	auto& node = *coord_->node_;

	if (node.question_sign_ && !node.question_) {
		if (token.is<lex::tokens::question_token>()) {
			node.question_ = token;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'?'", token->to_string());
	}

	if (!node.question_ && !node.colon_) {
		if (token.is<lex::tokens::plus_token>() ||
			token.is<lex::tokens::minus_token>()) {
			node.question_sign_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::question_token>()) {
			node.question_ = token;
			return state_result::stay();
		}
	}

	if (token.is<lex::tokens::colon_token>()) {
		node.colon_ = token;
		return state_result::push<mapped_value_state>(coord_);
	}

	// No value type — `{ [K in T] }` is legal; whatever follows is the
	// object state's problem (semicolon rules, TS7061, `}`).
	return state_result::complete(nullptr).reprocess();
}

accept_result mapped_suffix_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

mapped_value_state::mapped_value_state(type_mapped_state* coord)
	: coord_(coord) {}

state_result mapped_value_state::process(parser& /*p*/,
										 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();
	return state_result::push<type_expression_state>(coord_->ctx()).reprocess();
}

accept_result mapped_value_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	coord_->node_->value_type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(nullptr);
}
