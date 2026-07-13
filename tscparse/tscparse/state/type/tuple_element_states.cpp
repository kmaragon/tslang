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

#include "tuple_element_states.hpp"
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/labeled_tuple_element_question_after_type.hpp"
#include "../../error/rest_element_type_must_be_array.hpp"
#include "../../error/tuple_member_cannot_be_optional_and_rest.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"
#include "type_reference_state.hpp"

using namespace tscc::parse::state;

tuple_element_state::tuple_element_state(ast::type_context ctx)
	: node_(std::make_unique<ast::tuple_element_node>()), ctx_(ctx.nested()) {}

state_result tuple_element_state::process(parser& p, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		return state_result::push<tuple_element_rest_state>(this).reprocess();
	}

	if (type_done_) {
		// Post-type optional marker `[T?]`. Microsoft's postfix loop exits
		// on a preceding line break, so `[T \n ?]` is a separator error.
		if (token.is<lex::tokens::question_token>() &&
			!p.newline_before_current()) {
			if (node_->ellipsis_) {
				// `[...T?]` always fails downstream because the optional
				// wrapper adds `undefined` to the rest type; Microsoft
				// reports TS2574 on the element from the checker.
				throw rest_element_type_must_be_array(
					node_->ellipsis_.location());
			}
			if (node_->label_) {
				throw labeled_tuple_element_question_after_type(
					label_type_start_);
			}
			if (!node_->question_) {
				node_->question_ = token;
				return state_result::complete(std::move(node_));
			}
			// A second `?` falls through to the tuple separator error.
		}
		if (node_->ellipsis_ && node_->question_) {
			// `[...T?]` where the `?` was captured during label
			// disambiguation rather than as a post-type token.
			throw rest_element_type_must_be_array(node_->ellipsis_.location());
		}
		return state_result::complete(std::move(node_)).reprocess();
	}

	throw expected_token(token.location(), "tuple element",
						 token->to_string());
}

accept_result tuple_element_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	node_->type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	type_done_ = true;
	return accept_result::stay();
}

tuple_element_rest_state::tuple_element_rest_state(tuple_element_state* coord)
	: coord_(coord) {}

state_result tuple_element_rest_state::process(parser& /*p*/,
											   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::triple_dot_token>()) {
		coord_->node_->ellipsis_ = token;
		return state_result::push<tuple_element_dispatch_state>(coord_);
	}

	return state_result::push<tuple_element_dispatch_state>(coord_).reprocess();
}

accept_result tuple_element_rest_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class tuple_element_dispatch_state::visitor : public basic_state_visitor {
public:
	visitor(tuple_element_dispatch_state* s, const lex::source_location& loc,
			const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::basic_token&) const {
		if (tscc::parse::state::detail::can_be_identifier(token_)) {
			s_->coord_->captured_identifier_ = token_;
			return state_result::push<tuple_element_after_identifier_state>(
				s_->coord_);
		}
		return state_result::push<type_expression_state>(s_->coord_->ctx())
			.reprocess();
	}

	using basic_state_visitor::operator();

private:
	tuple_element_dispatch_state* s_;
	const lex::token& token_;
};

tuple_element_dispatch_state::tuple_element_dispatch_state(
	tuple_element_state* coord)
	: coord_(coord) {}

state_result tuple_element_dispatch_state::process(parser& /*p*/,
												   const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result tuple_element_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class tuple_element_after_identifier_state::visitor
	: public basic_state_visitor {
public:
	visitor(tuple_element_after_identifier_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::colon_token&) const {
		// label path: captured identifier is the label name.
		lex::token label = std::move(s_->coord_->captured_identifier_);
		s_->coord_->captured_identifier_ = lex::token{};
		detail::normalize_identifier(label);
		s_->coord_->node_->label_ = std::move(label);
		s_->coord_->node_->label_colon_ = token_;
		return state_result::push<tuple_element_label_type_state>(s_->coord_);
	}

	state_result operator()(const lex::tokens::question_token&) const {
		// Defer: could be labeled-optional (next is `:`) or
		// post-type-optional on bare identifier (next is `,`/`]`/etc.).
		s_->coord_->node_->question_ = token_;
		return state_result::push<tuple_element_after_question_state>(
			s_->coord_);
	}

	state_result operator()(const lex::tokens::basic_token&) const {
		// Bare type starting with the captured identifier; re-enter the
		// full expression ladder so unions, intersections, generics,
		// and postfix forms all apply.
		lex::token first = std::move(s_->coord_->captured_identifier_);
		s_->coord_->captured_identifier_ = lex::token{};
		return state_result::push<type_expression_state>(std::move(first),
														 s_->coord_->ctx())
			.reprocess();
	}

	using basic_state_visitor::operator();

private:
	tuple_element_after_identifier_state* s_;
	const lex::token& token_;
};

tuple_element_after_identifier_state::tuple_element_after_identifier_state(
	tuple_element_state* coord)
	: coord_(coord) {}

state_result tuple_element_after_identifier_state::process(
	parser& /*p*/, const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result tuple_element_after_identifier_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class tuple_element_after_question_state::visitor
	: public basic_state_visitor {
public:
	visitor(tuple_element_after_question_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::colon_token&) const {
		// labeled-optional: captured identifier is the label, question is kept
		if (s_->coord_->node_->ellipsis_) {
			// `[...name?: T]` — TS5085, anchored on the element start.
			throw tuple_member_cannot_be_optional_and_rest(
				s_->coord_->node_->ellipsis_.location());
		}
		lex::token label = std::move(s_->coord_->captured_identifier_);
		s_->coord_->captured_identifier_ = lex::token{};
		detail::normalize_identifier(label);
		s_->coord_->node_->label_ = std::move(label);
		s_->coord_->node_->label_colon_ = token_;
		return state_result::push<tuple_element_label_type_state>(s_->coord_);
	}

	state_result operator()(const lex::tokens::basic_token&) const {
		// post-type `?` on bare identifier type reference.
		lex::token first = std::move(s_->coord_->captured_identifier_);
		s_->coord_->captured_identifier_ = lex::token{};
		return state_result::push<type_reference_state>(std::move(first),
														s_->coord_->ctx())
			.reprocess();
	}

	using basic_state_visitor::operator();

private:
	tuple_element_after_question_state* s_;
	const lex::token& token_;
};

tuple_element_after_question_state::tuple_element_after_question_state(
	tuple_element_state* coord)
	: coord_(coord) {}

state_result tuple_element_after_question_state::process(
	parser& /*p*/, const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result tuple_element_after_question_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

tuple_element_label_type_state::tuple_element_label_type_state(
	tuple_element_state* coord)
	: coord_(coord) {}

state_result tuple_element_label_type_state::process(parser& /*p*/,
													  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	coord_->label_type_start_ = token.location();
	return state_result::push<type_expression_state>(coord_->ctx())
		.reprocess();
}

accept_result tuple_element_label_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

