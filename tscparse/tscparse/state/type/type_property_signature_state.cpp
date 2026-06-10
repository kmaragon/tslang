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
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

type_property_signature_state::type_property_signature_state(
	lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::property_signature_node>()), ctx_(ctx) {
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
}

state_result type_property_signature_state::process(parser& /*p*/,
													const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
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
	std::unique_ptr<ast::ast_node> /*child*/) {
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
	state_result operator()(const lex::tokens::default_token&) const {
		return adopt_name();
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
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
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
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
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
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

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "':'", token_->to_string());
	}

	using basic_state_visitor::operator();

private:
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
	coord_->node_->type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(nullptr);
}
