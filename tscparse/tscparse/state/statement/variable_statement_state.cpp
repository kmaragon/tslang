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

#include "variable_statement_state.hpp"
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/enum_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/of_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/using_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/statement/expression_statement_node.hpp"
#include "../../error/ambient_context_errors.hpp"
#include "../../error/destructuring_pattern_expected.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/identifier_expected.hpp"
#include "../../error/statement_placement_errors.hpp"
#include "../../parser.hpp"
#include "../binding_pattern_state.hpp"
#include "../expression/assignment_expression_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "../type/type_expression_state.hpp"
#include "../enum_state.hpp"
#include "expression_statement_state.hpp"

using namespace tscc::parse::state;

variable_statement_state::variable_statement_state(lex::token keyword,
												   ast::statement_context ctx,
												   mode parse_mode)
	: node_(std::make_unique<ast::variable_statement_node>(std::move(keyword))),
	  ctx_(ctx),
	  mode_(parse_mode) {}

variable_statement_state::variable_statement_state(lex::token await_keyword,
												   lex::token using_keyword,
												   ast::statement_context ctx)
	: node_(std::make_unique<ast::variable_statement_node>(
		  std::move(using_keyword))),
	  ctx_(ctx),
	  mode_(mode::statement) {
	node_->await_keyword_ = std::move(await_keyword);
}

bool variable_statement_state::keyword_is_contextual() const noexcept {
	// `let` and `using` double as identifiers; `await using` does not
	// re-read (the await dispatch already committed).
	return !node_->await_keyword_ &&
		   (node_->keyword().is<lex::tokens::let_token>() ||
			node_->keyword().is<lex::tokens::using_token>());
}

state_result variable_statement_state::process(parser& p,
											   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (expecting_ambient_initializer_) {
		// The `=` was consumed; TS1039 points at the initializer.
		throw initializers_not_allowed_in_ambient(token.location());
	}

	if (declarator_open_) {
		auto& decl = node_->declarators_.back();
		if (token.is<lex::tokens::exclamation_token>() && !decl.exclamation &&
			!decl.colon && !decl.eq) {
			decl.exclamation = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::colon_token>() && !decl.colon && !decl.eq) {
			decl.colon = token;
			expecting_type_ = true;
			return state_result::push<type_expression_state>(
				ast::type_context{});
		}
		if (token.is<lex::tokens::eq_token>() && !decl.eq) {
			if (ctx_.ambient) {
				// TS1039 points at the initializer, so wait for it.
				decl.eq = token;
				expecting_ambient_initializer_ = true;
				return state_result::stay();
			}
			decl.eq = token;
			expecting_initializer_ = true;
			ast::expression_context init_ctx;
			init_ctx.allows_in = mode_ != mode::for_init;
			return state_result::push<assignment_expression_state>(init_ctx);
		}
		declarator_open_ = false;
		// Fall through to list handling with this token.
	}

	if (started_ && !pending_declarator_) {
		if (token.is<lex::tokens::comma_token>()) {
			pending_declarator_ = true;
			return state_result::stay();
		}
		if (mode_ == mode::for_init) {
			// The `for` head owns `;` / `in` / `of`.
			if (token.is<lex::tokens::semicolon_token>() ||
				token.is<lex::tokens::in_token>() ||
				token.is<lex::tokens::of_token>()) {
				return state_result::complete(std::move(node_)).reprocess();
			}
			throw expected_token(token.location(), "';', 'in' or 'of'",
								 token->to_string());
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			// ASI — the token belongs to the enclosing construct.
			return state_result::complete(std::move(node_)).reprocess();
		}
		throw expected_token(token.location(), "';'", token->to_string());
	}

	if (!started_ && token.is<lex::tokens::enum_token>() &&
		node_->keyword().is<lex::tokens::const_token>()) {
		// `const enum E { }` — the whole statement is an enum; the
		// forwarding accept passes it through unchanged.
		expression_fallback_ = true;
		started_ = true;
		return state_result::push<enum_state>(std::move(node_->keyword_),
											  token);
	}

	// Declarator start: a binding name or a destructuring pattern.
	const bool starts_declarator =
		detail::can_be_identifier(token) ||
		token.is<lex::tokens::open_brace_token>() ||
		token.is<lex::tokens::open_bracket_token>();
	if (!started_ && starts_declarator && ctx_.single_statement &&
		mode_ == mode::statement &&
		!node_->keyword().is<lex::tokens::var_token>()) {
		// A lexical declaration as the lone `if`/loop body (`var` is a
		// plain statement and stays legal).
		throw declaration_only_inside_block(node_->keyword().location(),
											node_->keyword()->to_string());
	}
	if (token.is<lex::tokens::open_brace_token>() ||
		(token.is<lex::tokens::open_bracket_token>() &&
		 (!keyword_is_contextual() ||
		  !node_->keyword().is<lex::tokens::using_token>()))) {
		// `using` declarations bind identifiers only. Plain `using [x]`
		// never reaches here — Microsoft reads it as an element access
		// on the identifier `using`, and the contextual fallback below
		// does the same.
		if (node_->keyword().is<lex::tokens::using_token>()) {
			throw using_declarations_may_not_have_binding_patterns(
				token.location(),
				node_->await_keyword() ? "await using" : "using");
		}
		node_->declarators_.emplace_back();
		started_ = true;
		pending_declarator_ = false;
		expecting_pattern_ = true;
		return state_result::push<binding_pattern_state>(token);
	}
	if (detail::can_be_identifier(token)) {
		lex::token name = token;
		detail::normalize_identifier(name);
		auto& decl = node_->declarators_.emplace_back();
		decl.name = std::move(name);
		started_ = true;
		pending_declarator_ = false;
		declarator_open_ = true;
		return state_result::stay();
	}

	if (!started_ && keyword_is_contextual()) {
		// The keyword was an identifier after all (`let = 5`, `using(x)`).
		started_ = true;
		expression_fallback_ = true;
		lex::token name = node_->keyword_;
		detail::normalize_identifier(name);
		return state_result::push<expression_statement_state>(
				   std::make_unique<ast::identifier_expression_node>(
					   std::move(name)))
			.reprocess();
	}

	throw identifier_expected(token.location());
}

accept_result variable_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (expression_fallback_) {
		// The seeded expression statement is the whole statement.
		return accept_result::complete(std::move(child));
	}
	child = node_->adopt_child(std::move(child));
	auto& decl = node_->declarators_.back();
	if (expecting_pattern_) {
		decl.pattern = std::unique_ptr<const ast::binding_pattern>(
			static_cast<const ast::binding_pattern*>(child.release()));
		expecting_pattern_ = false;
		declarator_open_ = true;
		return accept_result::stay();
	}
	if (expecting_type_) {
		decl.type = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		expecting_type_ = false;
		declarator_open_ = true;
		return accept_result::stay();
	}
	decl.initializer = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	expecting_initializer_ = false;
	declarator_open_ = true;
	return accept_result::stay();
}

std::optional<state_result> variable_statement_state::on_eof() {
	if (started_ && !expecting_type_ && !expecting_initializer_ &&
		mode_ == mode::statement) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
