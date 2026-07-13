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

#pragma once

#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/await_token.hpp>
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/break_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/continue_token.hpp>
#include <tsclex/tokens/debugger_token.hpp>
#include <tsclex/tokens/delete_token.hpp>
#include <tsclex/tokens/do_token.hpp>
#include <tsclex/tokens/double_minus_token.hpp>
#include <tsclex/tokens/double_plus_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/false_token.hpp>
#include <tsclex/tokens/for_token.hpp>
#include <tsclex/tokens/from_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/if_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/interface_token.hpp>
#include <tsclex/tokens/interpolated_string_start_token.hpp>
#include <tsclex/tokens/jsx_element_start_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/null_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/regex_token.hpp>
#include <tsclex/tokens/require_token.hpp>
#include <tsclex/tokens/return_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/super_token.hpp>
#include <tsclex/tokens/switch_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/throw_token.hpp>
#include <tsclex/tokens/tilde_token.hpp>
#include <tsclex/tokens/true_token.hpp>
#include <tsclex/tokens/try_token.hpp>
#include <tsclex/tokens/type_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tsclex/tokens/undefined_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include <tsclex/tokens/void_token.hpp>
#include <tsclex/tokens/while_token.hpp>
#include <tsclex/tokens/with_token.hpp>
#include <tsclex/tokens/yield_token.hpp>
#include "../../ast/statement/statement_context.hpp"
#include "../../error/jump_statement_errors.hpp"
#include "../../error/statement_placement_errors.hpp"
#include <tsclex/tokens/enum_token.hpp>
#include "../class_state.hpp"
#include "../decorated_class_state.hpp"
#include "../enum_state.hpp"
#include "../function_state.hpp"
#include "../interface_state.hpp"
#include "../parser_state.hpp"
#include "../state_result.hpp"
#include "../type_state.hpp"
#include "block_state.hpp"
#include "contextual_dispatch_states.hpp"
#include "control_flow_states.hpp"
#include "expression_statement_state.hpp"
#include "jump_statement_states.hpp"
#include "switch_statement_state.hpp"
#include "try_statement_state.hpp"
#include "variable_statement_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Visitor for statement-position token dispatch
 *
 * Handles every construct legal where a statement is expected: the
 * statements themselves, the block-legal declarations (interface,
 * type alias, function, class, enum, var/let/const), and
 * expression-statement starts. `import`/`export`/`declare`/namespace
 * forms are module-scope-only and stay in module_scope_visitor.
 *
 * The jump statements consult the statement context: `return` outside
 * a function body is TS1108, `break` outside a loop or switch TS1105,
 * `continue` outside a loop TS1104.
 *
 * Inherits the basic_state_visitor fallback (TS1128).
 */
class statement_visitor : public basic_state_visitor {
public:
	statement_visitor(parser_state* s, const lex::source_location& loc,
					  const lex::token& token,
					  ast::statement_context ctx) noexcept
		: basic_state_visitor(s, loc), token_(token), ctx_(ctx) {}

	// --- statements ---

	state_result operator()(const lex::tokens::open_brace_token&) const {
		return state_result::push<block_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::semicolon_token&) const {
		return state_result::push<empty_statement_state>(token_);
	}
	state_result operator()(const lex::tokens::debugger_token&) const {
		return state_result::push<debugger_statement_state>(token_);
	}
	state_result operator()(const lex::tokens::if_token&) const {
		return state_result::push<if_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::while_token&) const {
		return state_result::push<while_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::do_token&) const {
		return state_result::push<do_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::for_token&) const {
		return state_result::push<for_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::switch_token&) const {
		return state_result::push<switch_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::try_token&) const {
		return state_result::push<try_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::throw_token&) const {
		return state_result::push<throw_statement_state>(token_);
	}
	state_result operator()(const lex::tokens::return_token&) const {
		if (!ctx_.allow_return) {
			throw return_outside_function_body(location);
		}
		return state_result::push<return_statement_state>(token_);
	}
	state_result operator()(const lex::tokens::break_token&) const {
		if (!ctx_.allow_break) {
			throw break_outside_iteration_or_switch(location);
		}
		return state_result::push<break_continue_statement_state>(
			token_, /*is_break=*/true);
	}
	state_result operator()(const lex::tokens::continue_token&) const {
		if (!ctx_.allow_continue) {
			throw continue_outside_iteration(location);
		}
		return state_result::push<break_continue_statement_state>(
			token_, /*is_break=*/false);
	}

	// --- declarations legal in blocks ---

	state_result operator()(const lex::tokens::var_token&) const {
		return state_result::push<variable_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::let_token&) const {
		return state_result::push<variable_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::const_token&) const {
		// `const enum` is handed off inside variable_statement_state.
		return state_result::push<variable_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::type_token&) const {
		return state_result::push<type_state>(token_);
	}
	state_result operator()(const lex::tokens::interface_token&) const {
		return state_result::push<interface_state>(token_);
	}
	state_result operator()(const lex::tokens::function_token&) const {
		return state_result::push<function_state>(token_);
	}
	state_result operator()(const lex::tokens::class_token&) const {
		return state_result::push<class_state>(token_);
	}
	state_result operator()(const lex::tokens::enum_token&) const {
		return state_result::push<enum_state>(lex::token{}, token_);
	}
	state_result operator()(const lex::tokens::using_token&) const {
		return state_result::push<variable_statement_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::abstract_token&) const {
		return state_result::push<abstract_class_dispatch_state>(token_);
	}

	// --- expression statement starts ---

	state_result operator()(const lex::tokens::identifier_token&) const {
		// Could be a label (`name: stmt`).
		return state_result::push<labeled_or_expression_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::as_token&) const {
		return state_result::push<labeled_or_expression_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::from_token&) const {
		return state_result::push<labeled_or_expression_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::assert_token&) const {
		return state_result::push<labeled_or_expression_state>(token_, ctx_);
	}
	state_result operator()(const lex::tokens::require_token&) const {
		return state_result::push<labeled_or_expression_state>(token_, ctx_);
	}

	state_result operator()(const lex::tokens::constant_value_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::true_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::false_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::null_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::undefined_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::regex_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::this_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::super_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::new_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::open_paren_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::open_bracket_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(
		const lex::tokens::interpolated_string_start_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::plus_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::minus_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::exclamation_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::tilde_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::typeof_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::void_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::delete_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::await_token&) const {
		// `await using` declarations vs await expressions.
		return state_result::push<await_statement_dispatch_state>(token_,
																  ctx_);
	}
	state_result operator()(const lex::tokens::async_token&) const {
		// `async function` declarations, `async:` labels, and async
		// arrow expression statements.
		return state_result::push<async_statement_dispatch_state>(token_,
																  ctx_);
	}
	state_result operator()(const lex::tokens::double_plus_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::double_minus_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::yield_token&) const {
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::less_token&) const {
		// Angle assertions / generic arrows at statement position.
		return dispatch_expression_statement();
	}
	state_result operator()(const lex::tokens::jsx_element_start_token&) const {
		return dispatch_expression_statement();
	}

	state_result operator()(const lex::tokens::at_token&) const {
		// Decorated class declaration (blocks admit class declarations).
		return state_result::push<decorated_class_state>(
			token_, /*allow_export=*/false, /*allow_anonymous=*/false);
	}

	state_result operator()(const lex::tokens::import_token&) const {
		// Only the expression forms (`import(`, `import.meta`) are
		// legal here; a declaration keeps today's TS1128.
		return state_result::push<import_statement_dispatch_state>(
			token_, /*allow_declaration=*/false);
	}

	[[noreturn]] state_result operator()(const lex::tokens::with_token&) const {
		// Modules are always strict; `with` is rejected at the keyword.
		throw with_statements_not_allowed(location);
	}

	using basic_state_visitor::operator();

private:
	state_result dispatch_expression_statement() const {
		return state_result::push<expression_statement_state>().reprocess();
	}

	const lex::token& token_;
	ast::statement_context ctx_;
};

}  // namespace tscc::parse::state
