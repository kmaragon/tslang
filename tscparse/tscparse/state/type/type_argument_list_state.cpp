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

#include "type_argument_list_state.hpp"
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/greater_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../../error/trailing_comma_not_allowed.hpp"
#include "../token_helpers.hpp"
#include "../state_result.hpp"
#include "type_expression_state.hpp"

using namespace tscc;
using namespace tscc::parse::state;

type_argument_list_state::type_argument_list_state(
	std::vector<std::unique_ptr<const ast::type_definition>>* arguments,
	lex::token* greater_than, ast::type_context ctx)
	: arguments_(arguments), greater_than_(greater_than), ctx_(ctx.nested()) {}

state_result type_argument_list_state::process(parser& p,
											   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!init_done_) {
		init_done_ = true;
		return state_result::push<type_expression_state>(ctx_).reprocess();
	}

	if (token.is<lex::tokens::comma_token>() && !separator_pending_) {
		// Unlike parameter lists, a trailing comma here is TS1009 —
		// reported at the comma if `>` follows.
		separator_pending_ = true;
		comma_location_ = token.location();
		return state_result::stay();
	}

	if (token.is<lex::tokens::greater_token>()) {
		if (separator_pending_) {
			// Grammar error; the list still closes (Microsoft keeps
			// the call reading of `f<T,>(x)` and reports TS1009).
			p.report_grammar_error(std::make_exception_ptr(
				trailing_comma_not_allowed(comma_location_)));
		}
		*greater_than_ = token;
		return state_result::complete(nullptr);
	}

	if (separator_pending_) {
		separator_pending_ = false;
		return state_result::push<type_expression_state>(ctx_).reprocess();
	}

	if (auto split = detail::split_first_greater(p, token)) {
		// `>>` closing nested generics (or `>=`-family before `=`);
		// consume this list's `>` and reprocess the remainder.
		*greater_than_ = std::move(split);
		return state_result::complete(nullptr).reprocess();
	}

	throw expected_token(token.location(), "',' or '>'", token->to_string());
}

accept_result type_argument_list_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	arguments_->emplace_back(std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release())));
	return accept_result::stay();
}
