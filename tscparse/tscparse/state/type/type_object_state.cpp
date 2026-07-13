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
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/export_token.hpp>
#include <tsclex/tokens/get_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/override_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/protected_token.hpp>
#include <tsclex/tokens/public_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/set_token.hpp>
#include <tsclex/tokens/static_token.hpp>
#include "../../ast/type/type_member_node.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/mapped_type_may_not_declare_properties.hpp"
#include "../../error/modifier_already_seen.hpp"
#include "../../error/modifier_cannot_appear_on_type_member.hpp"
#include "../../error/private_identifiers_not_allowed_outside_class_bodies.hpp"
#include "../../error/property_or_signature_expected.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_index_signature_state.hpp"
#include "type_mapped_state.hpp"
#include "type_property_signature_state.hpp"
#include "type_signature_states.hpp"

using namespace tscc::parse::state;

type_object_state::type_object_state(lex::token open_brace,
									 ast::type_context ctx, bool allow_mapped)
	: node_(std::make_unique<ast::object_type_node>(std::move(open_brace))),
	  ctx_(ctx),
	  allow_mapped_(allow_mapped) {}

state_result type_object_state::process(parser& /*p*/,
										const lex::token& token) {
	if (mapped_) {
		// The braced construct resolved to a mapped type: only its
		// closing `}` may follow (after `;`/line-break separation).
		if (token.is<lex::tokens::newline_token>() ||
			token.is<lex::tokens::semicolon_token>()) {
			mapped_separator_ok_ = true;
			return state_result::stay();
		}
		if (token.is<lex::tokens::close_brace_token>()) {
			mapped_->open_brace_ = std::move(node_->open_brace_);
			mapped_->close_brace_ = token;
			return state_result::complete(std::move(mapped_));
		}
		if (!mapped_separator_ok_) {
			throw expected_token(token.location(), "';'", token->to_string());
		}
		throw mapped_type_may_not_declare_properties(token.location());
	}

	if (token.is<lex::tokens::newline_token>() ||
		token.is<lex::tokens::semicolon_token>() ||
		token.is<lex::tokens::comma_token>()) {
		return state_result::stay();
	}

	if (token.is<lex::tokens::close_brace_token>()) {
		node_->close_brace_ = token;
		return state_result::complete(std::move(node_));
	}

	if (!first_member_loc_) {
		first_member_loc_ = token.location();
	}
	return state_result::push<type_object_member_state>(ctx_, allow_mapped_)
		.reprocess();
}

accept_result type_object_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (child->node_kind() == ast::ast_node::kind::type_definition) {
		// The member chain produced a mapped type node (the only
		// type_definition a member can bubble up).
		if (!node_->members_.empty()) {
			throw mapped_type_may_not_declare_properties(*first_member_loc_);
		}
		mapped_.reset(static_cast<ast::mapped_type_node*>(child.release()));
		return accept_result::stay();
	}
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
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::public_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::private_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::protected_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::static_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::export_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::declare_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::abstract_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::async_token&) const {
		return capture_modifier();
	}
	state_result operator()(const lex::tokens::override_token&) const {
		return capture_modifier();
	}

	state_result operator()(const lex::tokens::open_bracket_token&) const {
		// Index signature, computed property name, or mapped type member
		// — disambiguated by the tokens after the `[`.
		return state_result::push<member_computed_or_index_state>(
			token_, std::move(s_->readonly_), s_->ctx_, s_->allow_mapped_);
	}

	state_result operator()(const lex::tokens::plus_token&) const {
		return capture_mapped_sign();
	}
	state_result operator()(const lex::tokens::minus_token&) const {
		return capture_mapped_sign();
	}

	state_result operator()(const lex::tokens::identifier_token&) const {
		// Private names are class-only; reject rather than parse them as
		// ordinary property names. (Accessor names are deliberately not
		// guarded: Microsoft parses `{ get #x(): T }` without complaint.)
		if (detail::is_private_identifier(token_)) {
			throw private_identifiers_not_allowed_outside_class_bodies(
				location);
		}
		return dispatch_property();
	}
	state_result operator()(const lex::tokens::constant_value_token&) const {
		return dispatch_property();
	}
	state_result operator()(const lex::tokens::default_token&) const {
		return dispatch_property();
	}

	state_result operator()(const lex::tokens::open_paren_token&) const {
		// Call signature `(params): T` — readonly on it is TS1024,
		// thrown by the signature state.
		return state_result::push<type_call_signature_state>(
				   std::move(s_->readonly_), s_->ctx_)
			.reprocess();
	}
	state_result operator()(const lex::tokens::less_token&) const {
		// Generic call signature `<T>(params): T`.
		return state_result::push<type_call_signature_state>(
				   std::move(s_->readonly_), s_->ctx_)
			.reprocess();
	}

	state_result operator()(const lex::tokens::new_token&) const {
		// Construct signature `new (params): T`, or a property named
		// `new` — the signature state disambiguates on the next token.
		return state_result::push<type_construct_signature_state>(
			token_, std::move(s_->readonly_), s_->ctx_);
	}

	state_result operator()(const lex::tokens::get_token&) const {
		return dispatch_accessor();
	}
	state_result operator()(const lex::tokens::set_token&) const {
		return dispatch_accessor();
	}

	// Computed property names parse any assignment expression via
	// member_computed_or_index_state; whether the name resolves to a
	// legal literal-typed key is a later pass's concern (Microsoft
	// rejects non-literal-typed names with TS1169 at check time, and a
	// computed `[#x]` reports TS1170 before TS18016 there too).

	state_result operator()(const lex::tokens::basic_token&) const {
		// Any remaining keyword is a property/method name
		// (`{ type: T }`, `{ if(): void }`).
		if (detail::can_be_property_name(token_)) {
			return state_result::push<type_property_signature_state>(
				token_, std::move(s_->readonly_), s_->ctx_);
		}
		throw property_or_signature_expected(location);
	}

	using basic_state_visitor::operator();

private:
	state_result dispatch_property() const {
		return state_result::push<type_property_signature_state>(
			std::move(s_->readonly_), s_->ctx_).reprocess();
	}

	state_result dispatch_accessor() const {
		// Accessor signature `get name(): T` / `set name(v: T)`, or a
		// property named `get`/`set` — the signature state disambiguates
		// on the next token.
		return state_result::push<type_accessor_signature_state>(
			token_, std::move(s_->readonly_), s_->ctx_);
	}

	state_result capture_modifier() const {
		// Modifier keywords double as property names; the next token
		// resolves which (handled by the owning state's process).
		s_->pending_modifier_ = token_;
		return state_result::stay();
	}

	state_result capture_mapped_sign() const {
		// `+`/`-` can only begin a mapped type readonly sign, and only
		// before any `readonly` (Microsoft's lookahead rejects
		// `readonly +readonly` back to the type literal path → TS1131).
		// Interface bodies never take the mapped path at all.
		if (s_->readonly_ || !s_->allow_mapped_) {
			throw property_or_signature_expected(location);
		}
		s_->mapped_sign_ = token_;
		return state_result::stay();
	}

	type_object_member_state* s_;
	const lex::token& token_;
};

type_object_member_state::type_object_member_state(ast::type_context ctx,
												   bool allow_mapped)
	: ctx_(ctx.nested()), allow_mapped_(allow_mapped) {}

state_result type_object_member_state::process(parser& /*p*/,
											   const lex::token& token) {
	if (mapped_sign_) {
		if (token.is<lex::tokens::newline_token>()) {
			return state_result::stay();
		}
		// The sign only commits to the mapped path when `readonly`
		// follows; anything else falls back to the type literal
		// reading, where a bare sign is TS1131 at the sign.
		if (token.is<lex::tokens::readonly_token>()) {
			return state_result::push<type_mapped_state>(
				std::move(mapped_sign_), token, ctx_);
		}
		throw property_or_signature_expected(mapped_sign_.location());
	}

	if (pending_modifier_) {
		// A member continuation right after the captured keyword means
		// it was the property name (`{ readonly: T }`, `{ static(): T }`,
		// `{ public }`).
		if (token.is<lex::tokens::colon_token>() ||
			token.is<lex::tokens::question_token>() ||
			token.is<lex::tokens::open_paren_token>() ||
			token.is<lex::tokens::less_token>() ||
			token.is<lex::tokens::semicolon_token>() ||
			token.is<lex::tokens::comma_token>() ||
			token.is<lex::tokens::close_brace_token>() ||
			token.is<lex::tokens::newline_token>()) {
			lex::token name = std::move(pending_modifier_);
			pending_modifier_ = lex::token{};
			return state_result::push<type_property_signature_state>(
					   std::move(name), std::move(readonly_), ctx_)
				.reprocess();
		}

		// Otherwise the keyword modifies the member that follows. Only
		// `readonly` is legal on type members; the class-only modifiers
		// are TS1070.
		if (pending_modifier_.is<lex::tokens::readonly_token>()) {
			if (readonly_) {
				throw modifier_already_seen(pending_modifier_.location(),
											pending_modifier_->to_string());
			}
			readonly_ = std::move(pending_modifier_);
			pending_modifier_ = lex::token{};
			return state_result::stay().reprocess();
		}
		throw modifier_cannot_appear_on_type_member(
			pending_modifier_.location(), pending_modifier_->to_string());
	}

	return token.visit(visitor{this, token.location(), token});
}

accept_result type_object_member_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}
