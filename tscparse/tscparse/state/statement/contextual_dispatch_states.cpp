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

#include "contextual_dispatch_states.hpp"
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/using_token.hpp>
#include "../../error/declaration_or_statement_expected.hpp"
#include "../../error/expected_token.hpp"
#include "../../parser.hpp"
#include "../function_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "../import_state.hpp"
#include "expression_statement_state.hpp"
#include "jump_statement_states.hpp"
#include "variable_statement_state.hpp"

using namespace tscc::parse::state;

async_statement_dispatch_state::async_statement_dispatch_state(
	lex::token async_keyword, ast::statement_context ctx)
	: async_(std::move(async_keyword)), ctx_(ctx) {}

state_result async_statement_dispatch_state::process(parser& p,
													 const lex::token& token) {
	if (token.is<lex::tokens::function_token>() &&
		!p.newline_before_current()) {
		return state_result::push<function_state>(std::move(async_), token,
												  /*allow_anonymous=*/false);
	}
	if (token.is<lex::tokens::colon_token>()) {
		// `async:` — a label named async.
		lex::token name = std::move(async_);
		detail::normalize_identifier(name);
		return state_result::push<labeled_or_expression_state>(std::move(name),
															   ctx_)
			.reprocess();
	}
	// An expression statement whose head is `async`; hand the keyword
	// back so the expression machinery resolves arrows and calls.
	p.inject_token(std::move(async_));
	return state_result::push<expression_statement_state>().reprocess();
}

accept_result async_statement_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

await_statement_dispatch_state::await_statement_dispatch_state(
	lex::token await_keyword, ast::statement_context ctx)
	: await_(std::move(await_keyword)), ctx_(ctx) {}

state_result await_statement_dispatch_state::process(parser& p,
													 const lex::token& token) {
	if (using_) {
		// The token after `await using` decides: an identifier begins
		// the declaration; `[` re-reads the pair as an element access
		// (`await using[x]`), matching Microsoft.
		if ((detail::can_be_identifier(token) ||
			 token.is<lex::tokens::open_brace_token>()) &&
			!p.newline_before_current()) {
			// `{` also commits: `await using {a}` is TS1492 inside.
			return state_result::push<variable_statement_state>(
					   std::move(await_), std::move(using_), ctx_)
				.reprocess();
		}
		p.inject_token(std::move(using_));
		p.inject_token(std::move(await_));
		return state_result::push<expression_statement_state>().reprocess();
	}
	if (token.is<lex::tokens::using_token>() && !p.newline_before_current()) {
		using_ = token;
		return state_result::stay();
	}
	p.inject_token(std::move(await_));
	return state_result::push<expression_statement_state>().reprocess();
}

accept_result await_statement_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

async_function_dispatch_state::async_function_dispatch_state(
	lex::token async_keyword)
	: async_(std::move(async_keyword)) {}

state_result async_function_dispatch_state::process(parser& /*p*/,
													const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();
	if (token.is<lex::tokens::function_token>()) {
		return state_result::push<function_state>(std::move(async_), token,
												  /*allow_anonymous=*/false);
	}
	throw expected_token(token.location(), "'function'", token->to_string());
}

accept_result async_function_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

import_statement_dispatch_state::import_statement_dispatch_state(
	lex::token import_keyword, bool allow_declaration, bool equals_only)
	: import_(std::move(import_keyword)),
	  allow_declaration_(allow_declaration),
	  equals_only_(equals_only) {}

state_result import_statement_dispatch_state::process(
	parser& p, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::open_paren_token>() ||
		token.is<lex::tokens::dot_token>()) {
		// An expression statement (`import("m")`, `import.meta.url`);
		// hand the keyword back so the expression machinery sees it.
		p.inject_token(std::move(import_));
		return state_result::push<expression_statement_state>().reprocess();
	}
	if (!allow_declaration_) {
		throw declaration_or_statement_expected(import_.location());
	}
	return state_result::push<import_state>(std::move(import_), equals_only_)
		.reprocess();
}

accept_result import_statement_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}
