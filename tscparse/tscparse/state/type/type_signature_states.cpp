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

#include "type_signature_states.hpp"
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/property_name.hpp"
#include "../../error/computed_property_name_in_interface_must_be_literal.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/get_accessor_cannot_have_parameters.hpp"
#include "../../error/readonly_only_on_property_or_index.hpp"
#include "../../error/set_accessor_cannot_have_return_type.hpp"
#include "../../error/set_accessor_must_have_one_parameter.hpp"
#include "../expression/assignment_expression_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "parameter_list_state.hpp"
#include "return_type_state.hpp"
#include "type_expression_state.hpp"
#include "type_index_signature_state.hpp"
#include "type_mapped_state.hpp"
#include "type_parameter_list_state.hpp"
#include "type_property_signature_state.hpp"

using namespace tscc::parse::state;

signature_tail_state::signature_tail_state(
	std::vector<std::unique_ptr<const ast::type_parameter_node>>*
		type_parameters,
	lex::token* greater_than, lex::token* open_paren,
	std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
	lex::token* close_paren, lex::token* colon,
	std::unique_ptr<const ast::type_definition>* return_slot,
	ast::type_context ctx)
	: type_parameters_(type_parameters),
	  greater_than_(greater_than),
	  open_paren_(open_paren),
	  parameters_(parameters),
	  close_paren_(close_paren),
	  colon_(colon),
	  return_slot_(return_slot),
	  ctx_(ctx) {}

state_result signature_tail_state::process(parser& /*p*/,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!params_started_) {
		if (token.is<lex::tokens::less_token>() && !type_params_seen_) {
			type_params_seen_ = true;
			return state_result::push<type_parameter_list_state>(
				type_parameters_, greater_than_);
		}
		if (!token.is<lex::tokens::open_paren_token>()) {
			throw expected_token(token.location(), "'('",
								 token->to_string());
		}
		params_started_ = true;
		*open_paren_ = token;
		return state_result::push<parameter_list_state>(parameters_,
														close_paren_, ctx_);
	}

	if (params_done_ && !return_pushed_) {
		if (token.is<lex::tokens::colon_token>()) {
			return_pushed_ = true;
			*colon_ = token;
			return state_result::push<return_type_state>(ctx_);
		}
		return state_result::complete(nullptr).reprocess();
	}

	throw expected_token(token.location(), "'('", token->to_string());
}

accept_result signature_tail_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		// Type parameter and parameter lists complete with nullptr after
		// storing their results through the member pointers.
		if (params_started_) {
			params_done_ = true;
		}
		return accept_result::stay();
	}

	*return_slot_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(nullptr);
}

type_call_signature_state::type_call_signature_state(
	lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::call_signature_node>()), ctx_(ctx) {
	if (readonly_token) {
		throw readonly_only_on_property_or_index(readonly_token.location());
	}
}

state_result type_call_signature_state::process(parser& /*p*/,
												const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		return state_result::push<signature_tail_state>(
				   &node_->type_parameters_, &node_->greater_than_,
				   &node_->open_paren_, &node_->parameters_,
				   &node_->close_paren_, &node_->colon_,
				   &node_->return_type_, ctx_)
			.reprocess();
	}

	throw expected_token(token.location(), "member signature",
						 token->to_string());
}

accept_result type_call_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(std::move(node_));
}

type_construct_signature_state::type_construct_signature_state(
	lex::token new_keyword, lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::construct_signature_node>()),
	  readonly_(std::move(readonly_token)),
	  ctx_(ctx) {
	node_->new_ = std::move(new_keyword);
}

state_result type_construct_signature_state::process(parser& /*p*/,
													 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!resolved_) {
		resolved_ = true;
		if (token.is<lex::tokens::open_paren_token>() ||
			token.is<lex::tokens::less_token>()) {
			if (readonly_) {
				throw readonly_only_on_property_or_index(
					readonly_.location());
			}
			return state_result::push<signature_tail_state>(
					   &node_->type_parameters_, &node_->greater_than_,
					   &node_->open_paren_, &node_->parameters_,
					   &node_->close_paren_, &node_->colon_,
					   &node_->return_type_, ctx_)
				.reprocess();
		}

		// `new` was a property/method name (`{ new: T }`, `{ new(): T }`
		// is unreachable here, but `{ new?: T }` and `{ new: T }` are).
		property_path_ = true;
		return state_result::push<type_property_signature_state>(
				   std::move(node_->new_), std::move(readonly_), ctx_)
			.reprocess();
	}

	throw expected_token(token.location(), "member signature",
						 token->to_string());
}

accept_result type_construct_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (property_path_) {
		return accept_result::complete(std::move(child));
	}
	return accept_result::complete(std::move(node_));
}

type_method_signature_state::type_method_signature_state(
	std::unique_ptr<ast::property_signature_node> head, ast::type_context ctx)
	: node_(std::make_unique<ast::method_signature_node>()), ctx_(ctx) {
	if (head->readonly_) {
		throw readonly_only_on_property_or_index(head->readonly_.location());
	}
	node_->name_ = std::move(head->name_);
	node_->question_ = std::move(head->question_);
}

state_result type_method_signature_state::process(parser& /*p*/,
												  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		return state_result::push<signature_tail_state>(
				   &node_->type_parameters_, &node_->greater_than_,
				   &node_->open_paren_, &node_->parameters_,
				   &node_->close_paren_, &node_->colon_,
				   &node_->return_type_, ctx_)
			.reprocess();
	}

	throw expected_token(token.location(), "member signature",
						 token->to_string());
}

accept_result type_method_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(std::move(node_));
}

member_computed_or_index_state::member_computed_or_index_state(
	lex::token open_bracket, lex::token readonly_token, ast::type_context ctx,
	bool allow_mapped)
	: ctx_(ctx),
	  open_bracket_(std::move(open_bracket)),
	  readonly_(std::move(readonly_token)),
	  allow_mapped_(allow_mapped) {}

state_result member_computed_or_index_state::process(parser& /*p*/,
													 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (expression_) {
		if (token.is<lex::tokens::close_bracket_token>()) {
			expression_pushed_ = false;
			return state_result::push<type_property_signature_state>(
				ast::computed_property_name{std::move(open_bracket_),
											std::move(expression_), token},
				std::move(readonly_), ctx_);
		}
		throw expected_token(token.location(), "']'", token->to_string());
	}

	if (captured_) {
		if (token.is<lex::tokens::colon_token>()) {
			// `[name :` — an index signature after all.
			return state_result::push<type_index_signature_state>(
					   std::move(readonly_), std::move(open_bracket_),
					   std::move(captured_), ctx_)
				.reprocess();
		}
		if (token.is<lex::tokens::in_token>()) {
			if (!allow_mapped_) {
				// Interfaces never take the mapped path; Microsoft reads
				// the name as an `in`-expression, which can never have a
				// literal type — TS1169, deterministically.
				throw computed_property_name_in_interface_must_be_literal(
					open_bracket_.location());
			}
			// `[name in` — the whole braced construct is a mapped type;
			// the enclosing object state enforces member exclusivity.
			return state_result::push<type_mapped_state>(
				std::move(readonly_), std::move(open_bracket_),
				std::move(captured_), token, ctx_);
		}
		// Neither an index signature nor a mapped member: the captured
		// identifier begins the computed-name expression.
		expression_pushed_ = true;
		auto seed = std::make_unique<ast::identifier_expression_node>(
			std::move(captured_));
		captured_ = lex::token{};
		return state_result::push<assignment_expression_state>(
				   std::move(seed), ast::expression_context{})
			.reprocess();
	}

	if (!expression_pushed_) {
		if (detail::can_be_identifier(token)) {
			// Captured for the `name :` / `name in` lookahead.
			lex::token normalized = token;
			detail::normalize_identifier(normalized);
			captured_ = std::move(normalized);
			return state_result::stay();
		}
		expression_pushed_ = true;
		return state_result::push<assignment_expression_state>().reprocess();
	}

	throw expected_token(token.location(), "']'", token->to_string());
}

accept_result member_computed_or_index_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (expression_pushed_ && !expression_) {
		expression_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}
	return accept_result::complete(std::move(child));
}

type_accessor_signature_state::type_accessor_signature_state(
	lex::token accessor_keyword, lex::token readonly_token,
	ast::type_context ctx)
	: node_(std::make_unique<ast::accessor_signature_node>()),
	  readonly_(std::move(readonly_token)),
	  ctx_(ctx) {
	node_->accessor_keyword_ = std::move(accessor_keyword);
}

state_result type_accessor_signature_state::process(parser& /*p*/,
													const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!name_done_) {
		if (detail::can_be_property_name(token)) {
			if (readonly_) {
				throw readonly_only_on_property_or_index(
					readonly_.location());
			}
			name_done_ = true;
			node_->name_.emplace(token);
			return state_result::stay();
		}

		// `get`/`set` was a property/method name (`{ get: T }`,
		// `{ set(): void }`).
		property_path_ = true;
		return state_result::push<type_property_signature_state>(
				   std::move(node_->accessor_keyword_), std::move(readonly_),
				   ctx_)
			.reprocess();
	}

	if (!params_started_) {
		if (!token.is<lex::tokens::open_paren_token>()) {
			throw expected_token(token.location(), "'('",
								 token->to_string());
		}
		params_started_ = true;
		node_->open_paren_ = token;
		return state_result::push<parameter_list_state>(
			&node_->parameters_, &node_->close_paren_, ctx_);
	}

	if (params_done_ && !return_pushed_) {
		if (token.is<lex::tokens::colon_token>()) {
			if (!node_->is_getter()) {
				throw set_accessor_cannot_have_return_type(token.location());
			}
			return_pushed_ = true;
			node_->colon_ = token;
			return state_result::push<return_type_state>(ctx_);
		}
		return state_result::complete(std::move(node_)).reprocess();
	}

	throw expected_token(token.location(), "'('", token->to_string());
}

accept_result type_accessor_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (property_path_) {
		return accept_result::complete(std::move(child));
	}

	if (!child) {
		params_done_ = true;
		// Accessor arity is a parse-time grammar restriction.
		if (node_->is_getter() && !node_->parameters_.empty()) {
			throw get_accessor_cannot_have_parameters(
				node_->open_paren_.location());
		}
		if (!node_->is_getter() && node_->parameters_.size() != 1) {
			throw set_accessor_must_have_one_parameter(
				node_->open_paren_.location());
		}
		return accept_result::stay();
	}

	node_->return_type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(std::move(node_));
}
