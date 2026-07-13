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
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/await_token.hpp>
#include <tsclex/tokens/yield_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/delete_token.hpp>
#include <tsclex/tokens/double_minus_token.hpp>
#include <tsclex/tokens/double_plus_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/export_token.hpp>
#include <tsclex/tokens/false_token.hpp>
#include <tsclex/tokens/from_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/jsx_element_start_token.hpp>
#include <tsclex/tokens/interface_token.hpp>
#include <tsclex/tokens/interpolated_string_start_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/module_token.hpp>
#include <tsclex/tokens/namespace_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/null_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/regex_token.hpp>
#include <tsclex/tokens/require_token.hpp>
#include <tsclex/tokens/super_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/tilde_token.hpp>
#include <tsclex/tokens/true_token.hpp>
#include <tsclex/tokens/type_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tsclex/tokens/undefined_token.hpp>
#include <tsclex/tokens/void_token.hpp>
#include "../error/declare_in_ambient_context.hpp"
#include "../error/statements_not_allowed_in_ambient.hpp"
#include <tsclex/tokens/enum_token.hpp>
#include "class_state.hpp"
#include "enum_state.hpp"
#include "declare_state.hpp"
#include "export_state.hpp"
#include "function_state.hpp"
#include "import_state.hpp"
#include "interface_state.hpp"
#include "namespace_state.hpp"
#include "parser_state.hpp"
#include "state_result.hpp"
#include "decorated_class_state.hpp"
#include "statement/contextual_dispatch_states.hpp"
#include "statement/statement_visitor.hpp"
#include "type_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Visitor for declaration scope token processing
 *
 * Handles content tokens valid at declaration scopes: module (file) scope,
 * namespace scope, ambient module, and ambient namespace. These four scopes
 * share ~90% of their legal constructs, differing only along two axes:
 *
 * - \p ambient: when true, `declare` throws TS1038 and statements are illegal.
 *   Set by declare_module_state and future declare_namespace_state.
 * - \p module_like: when true, full ES imports are allowed. When false, only
 *   `import X = Y.Z` alias form is legal (namespace scopes).
 *
 * Framing tokens like `}` are handled by the owning state before delegating
 * to this visitor.
 *
 * Inherits from basic_state_visitor which provides the fallback
 * that throws declaration_or_statement_expected (TS1128).
 * Token-specific handlers are added as operator() overloads.
 */
class module_scope_visitor : public basic_state_visitor {
public:
	module_scope_visitor(parser_state* s,
						 const lex::source_location& loc,
						 const lex::token& token,
						 bool ambient = false,
						 bool module_like = true) noexcept
		: basic_state_visitor(s, loc),
		  token_(token),
		  ambient_(ambient),
		  module_like_(module_like) {}

	state_result operator()(const lex::tokens::import_token&) const {
		if (ambient_) {
			// Expression forms are statements (TS1036 inside); only the
			// declaration is legal, so skip the dispatch.
			return state_result::push<import_state>(
				token_, /*equals_only=*/!module_like_);
		}
		return state_result::push<import_statement_dispatch_state>(
			token_, /*allow_declaration=*/true,
			/*equals_only=*/!module_like_);
	}

	state_result operator()(const lex::tokens::declare_token&) const {
		if (ambient_) {
			throw declare_in_ambient_context(location);
		}

		return state_result::push<declare_state>(token_);
	}

	state_result operator()(const lex::tokens::namespace_token&) const {
		return state_result::push<namespace_state>(token_, ambient_);
	}

	state_result operator()(const lex::tokens::module_token&) const {
		return state_result::push<namespace_state>(token_, ambient_);
	}

	state_result operator()(const lex::tokens::export_token&) const {
		return state_result::push<export_state>(token_, module_like_);
	}

	state_result operator()(const lex::tokens::type_token&) const {
		return state_result::push<type_state>(token_);
	}

	state_result operator()(const lex::tokens::interface_token&) const {
		return state_result::push<interface_state>(token_);
	}

	state_result operator()(const lex::tokens::function_token&) const {
		// A declaration, so no TS1036 gate: ambient contexts allow
		// bodiless functions; a body reports TS1183 inside.
		return state_result::push<function_state>(
			token_, /*allow_anonymous=*/false, ambient_);
	}

	state_result operator()(const lex::tokens::at_token&) const {
		// Decorated class declaration (`@dec [export] [abstract] class`).
		return state_result::push<decorated_class_state>(
			token_, /*allow_export=*/true, /*allow_anonymous=*/false);
	}

	state_result operator()(const lex::tokens::class_token&) const {
		// A declaration, so no TS1036 gate; member bodies report TS1183.
		return state_result::push<class_state>(
			token_, /*allow_anonymous=*/false, ambient_);
	}

	state_result operator()(const lex::tokens::enum_token&) const {
		// Ambient enums are legal, so not gated.
		return state_result::push<enum_state>(lex::token{}, token_);
	}

	// Statements and block-legal declarations delegate to
	// statement_visitor after the ambient gate (TS1036). The jump
	// statements go through too: statement_visitor reports TS1108/
	// TS1105/TS1104 from the default (all-false) statement context.
	state_result operator()(const lex::tokens::identifier_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::constant_value_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::true_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::false_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::null_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::undefined_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::regex_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::this_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::super_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::new_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::open_paren_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::open_bracket_token&) const {
		return dispatch_statement();
	}
	state_result operator()(
		const lex::tokens::interpolated_string_start_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::plus_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::minus_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::exclamation_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::tilde_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::typeof_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::void_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::delete_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::await_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::async_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::using_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::abstract_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::yield_token&) const {
		// Always reserved in modules; parses as a yield expression and
		// the generator-context check happens later.
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::double_plus_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::double_minus_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::less_token&) const {
		// Angle assertions / generic arrows at statement position.
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::jsx_element_start_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::as_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::from_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::assert_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::require_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::open_brace_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::semicolon_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::debugger_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::if_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::while_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::do_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::for_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::switch_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::try_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::throw_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::return_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::break_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::continue_token&) const {
		return dispatch_statement();
	}
	state_result operator()(const lex::tokens::with_token&) const {
		// Routes to statement_visitor's TS1101.
		return dispatch_statement();
	}
	// var/let/const are declarations, legal in all four declaration
	// scopes (bare `var x: number;` inside an ambient module is
	// implicitly ambient) — so no TS1036 gate.
	state_result operator()(const lex::tokens::var_token&) const {
		return state_result::push<variable_statement_state>(
			token_, declaration_context());
	}
	state_result operator()(const lex::tokens::let_token&) const {
		return state_result::push<variable_statement_state>(
			token_, declaration_context());
	}
	state_result operator()(const lex::tokens::const_token&) const {
		return state_result::push<variable_statement_state>(
			token_, declaration_context());
	}

	using basic_state_visitor::operator();

private:
	/// Context for declarations that inherit this scope's ambience
	/// (`var x = 1;` inside `declare namespace` is TS1039).
	[[nodiscard]] ast::statement_context declaration_context() const noexcept {
		ast::statement_context ctx;
		ctx.ambient = ambient_;
		return ctx;
	}

	state_result dispatch_statement() const {
		if (ambient_) {
			throw statements_not_allowed_in_ambient(location);
		}
		return token_.visit(statement_visitor{
			state, location, token_, ast::statement_context{}});
	}

	const lex::token& token_;
	bool ambient_;
	bool module_like_;
};

}  // namespace tscc::parse::state
