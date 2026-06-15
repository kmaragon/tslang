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

#include "type_property_signature_state.hpp"
#include <stdexcept>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"
#include "type_signature_states.hpp"

using namespace tscc::parse::state;

type_property_signature_state::type_property_signature_state(
	lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::property_signature_node>()), ctx_(ctx) {
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
}

type_property_signature_state::type_property_signature_state(
	lex::token name, lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::property_signature_node>()), ctx_(ctx) {
	node_->name_ = std::move(name);
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
}

type_property_signature_state::type_property_signature_state(
	lex::token open_bracket, ast::qualified_name computed_name,
	lex::token literal_name, lex::token close_bracket,
	lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::property_signature_node>()), ctx_(ctx) {
	node_->computed_open_bracket_ = std::move(open_bracket);
	node_->computed_name_ = std::move(computed_name);
	node_->name_ = std::move(literal_name);
	node_->computed_close_bracket_ = std::move(close_bracket);
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
}

state_result type_property_signature_state::process(parser& /*p*/,
													const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		if (node_->name_ || node_->computed_open_bracket_) {
			return state_result::push<property_signature_question_state>(this)
				.reprocess();
		}
		return state_result::push<property_signature_name_state>(this)
			.reprocess();
	}

	// Should not be called again — the chain handles everything up through
	// the type expression and cascades up to complete the coord via
	// accept_child.
	throw std::logic_error(
		"type_property_signature_state received unexpected token after chain "
		"completion");
}

accept_result type_property_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (child) {
		// The colon position resolved the member as a method signature;
		// the method node bubbles through in place of the property.
		return accept_result::complete(std::move(child));
	}
	return accept_result::complete(std::move(node_));
}

class property_signature_name_state::visitor : public basic_state_visitor {
public:
	visitor(property_signature_name_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::identifier_token&) const {
		return adopt_name();
	}
	state_result operator()(const lex::tokens::constant_value_token&) const {
		return adopt_name();
	}

	state_result operator()(const lex::tokens::basic_token&) const {
		// Keywords are legal property names (`{ type: T }`).
		if (detail::can_be_property_name(token_)) {
			return adopt_name();
		}
		throw expected_token(location, "property name",
							 token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	state_result adopt_name() const {
		s_->coord_->node_->name_ = token_;
		return state_result::push<property_signature_question_state>(
			s_->coord_);
	}

	property_signature_name_state* s_;
	const lex::token& token_;
};

property_signature_name_state::property_signature_name_state(
	type_property_signature_state* coord)
	: coord_(coord) {}

state_result property_signature_name_state::process(parser& /*p*/,
													const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result property_signature_name_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class property_signature_question_state::visitor
	: public basic_state_visitor {
public:
	visitor(property_signature_question_state* s,
			const lex::source_location& /*loc*/,
			const lex::token& token) noexcept
		: basic_state_visitor(s, token.location()), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::question_token&) const {
		s_->coord_->node_->question_ = token_;
		return state_result::push<property_signature_colon_state>(s_->coord_);
	}

	state_result operator()(const lex::tokens::basic_token&) const {
		// No `?` present — pass through to colon.
		return state_result::push<property_signature_colon_state>(s_->coord_)
			.reprocess();
	}

	using basic_state_visitor::operator();

private:
	property_signature_question_state* s_;
	const lex::token& token_;
};

property_signature_question_state::property_signature_question_state(
	type_property_signature_state* coord)
	: coord_(coord) {}

state_result property_signature_question_state::process(
	parser& /*p*/, const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result property_signature_question_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class property_signature_colon_state::visitor : public basic_state_visitor {
public:
	visitor(property_signature_colon_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::colon_token&) const {
		s_->coord_->node_->colon_ = token_;
		return state_result::push<type_expression_state>(s_->coord_->ctx());
	}

	state_result operator()(const lex::tokens::open_paren_token&) const {
		return dispatch_method();
	}
	state_result operator()(const lex::tokens::less_token&) const {
		return dispatch_method();
	}

	// A property signature's type annotation is optional; member
	// terminators end it as an implicitly-any property.
	state_result operator()(const lex::tokens::semicolon_token&) const {
		return complete_without_type();
	}
	state_result operator()(const lex::tokens::comma_token&) const {
		return complete_without_type();
	}
	state_result operator()(const lex::tokens::close_brace_token&) const {
		return complete_without_type();
	}
	state_result operator()(const lex::tokens::newline_token&) const {
		return complete_without_type();
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "':'", token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	state_result dispatch_method() const {
		// `name(` / `name<` resolves the member as a method signature;
		// the whole property head transfers onto it (a readonly method
		// is TS1024, thrown by the method state).
		return state_result::push<type_method_signature_state>(
				   std::move(s_->coord_->node_), s_->coord_->ctx())
			.reprocess();
	}

	state_result complete_without_type() const {
		return state_result::complete(nullptr).reprocess();
	}

	property_signature_colon_state* s_;
	const lex::token& token_;
};

property_signature_colon_state::property_signature_colon_state(
	type_property_signature_state* coord)
	: coord_(coord) {}

state_result property_signature_colon_state::process(parser& /*p*/,
													 const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result property_signature_colon_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (child && child->node_kind() == ast::ast_node::kind::type_member) {
		// Method signature resolved at this position bubbles through.
		return accept_result::complete(std::move(child));
	}
	coord_->node_->type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(nullptr);
}
