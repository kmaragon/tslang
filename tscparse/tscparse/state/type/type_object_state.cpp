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

#include "type_object_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/get_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/set_token.hpp>
#include "../../ast/type/type_member_node.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "type_index_signature_state.hpp"
#include "type_property_signature_state.hpp"

using namespace tscc::parse::state;

type_object_state::type_object_state(lex::token open_brace,
									 ast::type_context ctx)
	: node_(std::make_unique<ast::object_type_node>(std::move(open_brace))),
	  ctx_(ctx) {}

state_result type_object_state::process(parser& /*p*/,
										const lex::token& token) {
	if (token.is<lex::tokens::newline_token>() ||
		token.is<lex::tokens::semicolon_token>() ||
		token.is<lex::tokens::comma_token>()) {
		return state_result::stay();
	}

	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	return state_result::push<type_object_member_state>(ctx_).reprocess();
}

accept_result type_object_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	auto member = std::unique_ptr<const ast::type_member_node>(
		static_cast<const ast::type_member_node*>(child.release()));
	node_->members_.emplace_back(std::move(member));
	return accept_result::stay();
}

class type_object_member_state::visitor : public basic_state_visitor {
public:
	visitor(type_object_member_state* s, const lex::source_location& loc,
			const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::readonly_token&) const {
		if (s_->readonly_) {
			throw expected_token(location, "member signature",
								 token_->to_string());
		}
		s_->readonly_ = token_;
		return state_result::stay();
	}

	state_result operator()(const lex::tokens::open_bracket_token&) const {
		return state_result::push<type_index_signature_state>(
			std::move(s_->readonly_), s_->ctx_).reprocess();
	}

	state_result operator()(const lex::tokens::identifier_token&) const {
		return dispatch_property();
	}
	state_result operator()(const lex::tokens::constant_value_token&) const {
		return dispatch_property();
	}
	state_result operator()(const lex::tokens::default_token&) const {
		return dispatch_property();
	}

	// TODO: call signature — `(params): T`
	[[noreturn]] state_result operator()(
		const lex::tokens::open_paren_token&) const {
		throw expected_token(location,
							 "property or index signature "
							 "(call signatures not yet supported)",
							 token_->to_string());
	}

	// TODO: construct signature — `new (params): T`
	[[noreturn]] state_result operator()(
		const lex::tokens::new_token&) const {
		throw expected_token(location,
							 "property or index signature "
							 "(construct signatures not yet supported)",
							 token_->to_string());
	}

	// TODO: accessor signature — `get name(): T` / `set name(v: T)`
	[[noreturn]] state_result operator()(
		const lex::tokens::get_token&) const {
		throw expected_token(location,
							 "property or index signature "
							 "(accessor signatures not yet supported)",
							 token_->to_string());
	}
	[[noreturn]] state_result operator()(
		const lex::tokens::set_token&) const {
		throw expected_token(location,
							 "property or index signature "
							 "(accessor signatures not yet supported)",
							 token_->to_string());
	}

	// TODO: method signature — `name(params): T`. This overlaps with
	// property signatures on the first token; disambiguated by the
	// token after the name (`(` → method, `?`/`:` → property). Not
	// supported yet.

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "member signature",
							 token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	state_result dispatch_property() const {
		return state_result::push<type_property_signature_state>(
			std::move(s_->readonly_), s_->ctx_).reprocess();
	}

	type_object_member_state* s_;
	const lex::token& token_;
};

type_object_member_state::type_object_member_state(ast::type_context ctx)
	: ctx_(ctx) {}

state_result type_object_member_state::process(parser& /*p*/,
											   const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result type_object_member_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}
