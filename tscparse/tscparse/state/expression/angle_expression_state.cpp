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

#include "angle_expression_state.hpp"
#include <tsclex/tokens/greater_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../ast/expression/arrow_function_expression_node.hpp"
#include "../../ast/expression/type_assertion_expression_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "../type/type_expression_state.hpp"
#include "../type/type_parameter_list_state.hpp"
#include "paren_or_arrow_state.hpp"
#include "unary_expression_state.hpp"

using namespace tscc::parse::state;

angle_expression_state::angle_expression_state(const lex::token& less,
											   ast::expression_context ctx,
											   mode parse_mode)
	: less_(less), ctx_(ctx), mode_(parse_mode) {}

state_result angle_expression_state::process(parser& p,
											 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (mode_ == mode::arrow_speculation) {
		if (held_arrow_) {
			// The generic arrow reading held.
			p.commit_speculation();
			return state_result::complete(std::move(held_arrow_)).reprocess();
		}
		if (abort_pending_) {
			// `<T>(x)` without `=>` — replay as an angle assertion. The
			// deferred unwind pops this state before the token re-reads.
			p.abort_speculation();
			return state_result::stay().reprocess();
		}
		if (!list_pushed_) {
			list_pushed_ = true;
			return state_result::push<type_parameter_list_state>(
					   &type_parameters_, &greater_)
				.reprocess();
		}
		if (list_done_ && !head_pushed_) {
			if (token.is<lex::tokens::open_paren_token>()) {
				head_pushed_ = true;
				return state_result::push<paren_or_arrow_state>(
					token, ctx_, std::move(less_),
					std::move(type_parameters_), std::move(greater_));
			}
			// Not an arrow head — replay as an assertion.
			p.abort_speculation();
			return state_result::stay().reprocess();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	// Assertion mode: `<` Type `>` UnaryExpression.
	if (!type_pushed_) {
		type_pushed_ = true;
		return state_result::push<type_expression_state>(ast::type_context{})
			.reprocess();
	}
	if (type_ && !greater_) {
		if (token.is<lex::tokens::greater_token>()) {
			greater_ = token;
			operand_pushed_ = true;
			return state_result::push<unary_expression_state>(ctx_);
		}
		if (auto split = detail::split_first_greater(p, token)) {
			// A compound like `>>` closes this assertion and leaves the
			// remainder for an enclosing one (`<T><U>x` corners).
			greater_ = std::move(split);
			operand_pushed_ = true;
			return state_result::push<unary_expression_state>(ctx_);
		}
		throw expected_token(token.location(), "'>'", token->to_string());
	}
	throw expected_token(token.location(), "'>'", token->to_string());
}

accept_result angle_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (mode_ == mode::arrow_speculation) {
		if (!child) {
			// The type parameter list wrote through the pointers.
			list_done_ = true;
			return accept_result::stay();
		}
		if (child->node_kind() == ast::ast_node::kind::expression &&
			static_cast<const ast::expression_node&>(*child)
					.expression_kind() ==
				ast::expression_node::kind::arrow_function) {
			// Hold the arrow until the next process() call, which has
			// the parser to commit the speculation.
			held_arrow_ = std::move(child);
			return accept_result::stay();
		}
		// `<T>(x)` — a parenthesized expression, not an arrow: the
		// whole thing re-reads as an angle assertion via replay.
		abort_pending_ = true;
		return accept_result::stay();
	}

	if (operand_pushed_) {
		auto operand = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::complete(
			std::make_unique<ast::type_assertion_expression_node>(
				std::move(less_), std::move(type_), std::move(greater_),
				std::move(operand)));
	}
	type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::stay();
}

std::optional<state_result> angle_expression_state::on_eof() {
	if (held_arrow_) {
		return state_result::complete(std::move(held_arrow_));
	}
	return std::nullopt;
}
