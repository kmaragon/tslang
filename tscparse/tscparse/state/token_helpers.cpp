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

#include "token_helpers.hpp"
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/interpolated_string_start_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/regex_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/tilde_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/double_plus_token.hpp>
#include <tsclex/tokens/double_minus_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/accessor_token.hpp>
#include <tsclex/tokens/any_token.hpp>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/asserts_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/await_token.hpp>
#include <tsclex/tokens/bigint_token.hpp>
#include <tsclex/tokens/boolean_token.hpp>
#include <tsclex/tokens/break_token.hpp>
#include <tsclex/tokens/case_token.hpp>
#include <tsclex/tokens/catch_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/constructor_token.hpp>
#include <tsclex/tokens/continue_token.hpp>
#include <tsclex/tokens/debugger_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/delete_token.hpp>
#include <tsclex/tokens/do_token.hpp>
#include <tsclex/tokens/else_token.hpp>
#include <tsclex/tokens/enum_token.hpp>
#include <tsclex/tokens/export_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/false_token.hpp>
#include <tsclex/tokens/finally_token.hpp>
#include <tsclex/tokens/for_token.hpp>
#include <tsclex/tokens/from_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/get_token.hpp>
#include <tsclex/tokens/global_token.hpp>
#include <tsclex/tokens/if_token.hpp>
#include <tsclex/tokens/implements_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/infer_token.hpp>
#include <tsclex/tokens/instanceof_token.hpp>
#include <tsclex/tokens/interface_token.hpp>
#include <tsclex/tokens/intrinsic_token.hpp>
#include <tsclex/tokens/is_token.hpp>
#include <tsclex/tokens/keyof_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/module_token.hpp>
#include <tsclex/tokens/namespace_token.hpp>
#include <tsclex/tokens/never_token.hpp>
#include <tsclex/tokens/new_token.hpp>
#include <tsclex/tokens/null_token.hpp>
#include <tsclex/tokens/number_token.hpp>
#include <tsclex/tokens/object_token.hpp>
#include <tsclex/tokens/of_token.hpp>
#include <tsclex/tokens/out_token.hpp>
#include <tsclex/tokens/override_token.hpp>
#include <tsclex/tokens/package_token.hpp>
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/protected_token.hpp>
#include <tsclex/tokens/public_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/require_token.hpp>
#include <tsclex/tokens/return_token.hpp>
#include <tsclex/tokens/satisfies_token.hpp>
#include <tsclex/tokens/set_token.hpp>
#include <tsclex/tokens/static_token.hpp>
#include <tsclex/tokens/string_token.hpp>
#include <tsclex/tokens/super_token.hpp>
#include <tsclex/tokens/switch_token.hpp>
#include <tsclex/tokens/symbol_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/throw_token.hpp>
#include <tsclex/tokens/true_token.hpp>
#include <tsclex/tokens/try_token.hpp>
#include <tsclex/tokens/type_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tsclex/tokens/undefined_token.hpp>
#include <tsclex/tokens/unique_token.hpp>
#include <tsclex/tokens/unknown_token.hpp>
#include <tsclex/tokens/using_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include <tsclex/tokens/void_token.hpp>
#include <tsclex/tokens/while_token.hpp>
#include <tsclex/tokens/with_token.hpp>
#include <tsclex/tokens/yield_token.hpp>
#include <tsclex/tokens/double_greater_eq_token.hpp>
#include <tsclex/tokens/double_greater_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/greater_eq_token.hpp>
#include <tsclex/tokens/greater_token.hpp>
#include <tsclex/tokens/triple_greater_eq_token.hpp>
#include <tsclex/tokens/triple_greater_token.hpp>
#include "../parser.hpp"

namespace tscc::parse::state::detail {

namespace {

/**
 * \brief Enumerates every token type that is a legal property name
 *
 * Identifiers and literal names first, then every keyword — reserved
 * and contextual alike. Punctuation, operators, literals machinery,
 * and trivia fall through to the basic_token overload.
 */
struct property_name_visitor {
	bool operator()(const lex::tokens::identifier_token&) const {
		return true;
	}
	bool operator()(const lex::tokens::constant_value_token&) const {
		return true;
	}

	bool operator()(const lex::tokens::abstract_token&) const { return true; }
	bool operator()(const lex::tokens::accessor_token&) const { return true; }
	bool operator()(const lex::tokens::any_token&) const { return true; }
	bool operator()(const lex::tokens::as_token&) const { return true; }
	bool operator()(const lex::tokens::assert_token&) const { return true; }
	bool operator()(const lex::tokens::asserts_token&) const { return true; }
	bool operator()(const lex::tokens::async_token&) const { return true; }
	bool operator()(const lex::tokens::await_token&) const { return true; }
	bool operator()(const lex::tokens::bigint_token&) const { return true; }
	bool operator()(const lex::tokens::boolean_token&) const { return true; }
	bool operator()(const lex::tokens::break_token&) const { return true; }
	bool operator()(const lex::tokens::case_token&) const { return true; }
	bool operator()(const lex::tokens::catch_token&) const { return true; }
	bool operator()(const lex::tokens::class_token&) const { return true; }
	bool operator()(const lex::tokens::const_token&) const { return true; }
	bool operator()(const lex::tokens::constructor_token&) const { return true; }
	bool operator()(const lex::tokens::continue_token&) const { return true; }
	bool operator()(const lex::tokens::debugger_token&) const { return true; }
	bool operator()(const lex::tokens::declare_token&) const { return true; }
	bool operator()(const lex::tokens::default_token&) const { return true; }
	bool operator()(const lex::tokens::delete_token&) const { return true; }
	bool operator()(const lex::tokens::do_token&) const { return true; }
	bool operator()(const lex::tokens::else_token&) const { return true; }
	bool operator()(const lex::tokens::enum_token&) const { return true; }
	bool operator()(const lex::tokens::export_token&) const { return true; }
	bool operator()(const lex::tokens::extends_token&) const { return true; }
	bool operator()(const lex::tokens::false_token&) const { return true; }
	bool operator()(const lex::tokens::finally_token&) const { return true; }
	bool operator()(const lex::tokens::for_token&) const { return true; }
	bool operator()(const lex::tokens::from_token&) const { return true; }
	bool operator()(const lex::tokens::function_token&) const { return true; }
	bool operator()(const lex::tokens::get_token&) const { return true; }
	bool operator()(const lex::tokens::global_token&) const { return true; }
	bool operator()(const lex::tokens::if_token&) const { return true; }
	bool operator()(const lex::tokens::implements_token&) const { return true; }
	bool operator()(const lex::tokens::import_token&) const { return true; }
	bool operator()(const lex::tokens::in_token&) const { return true; }
	bool operator()(const lex::tokens::infer_token&) const { return true; }
	bool operator()(const lex::tokens::instanceof_token&) const { return true; }
	bool operator()(const lex::tokens::interface_token&) const { return true; }
	bool operator()(const lex::tokens::intrinsic_token&) const { return true; }
	bool operator()(const lex::tokens::is_token&) const { return true; }
	bool operator()(const lex::tokens::keyof_token&) const { return true; }
	bool operator()(const lex::tokens::let_token&) const { return true; }
	bool operator()(const lex::tokens::module_token&) const { return true; }
	bool operator()(const lex::tokens::namespace_token&) const { return true; }
	bool operator()(const lex::tokens::never_token&) const { return true; }
	bool operator()(const lex::tokens::new_token&) const { return true; }
	bool operator()(const lex::tokens::null_token&) const { return true; }
	bool operator()(const lex::tokens::number_token&) const { return true; }
	bool operator()(const lex::tokens::object_token&) const { return true; }
	bool operator()(const lex::tokens::of_token&) const { return true; }
	bool operator()(const lex::tokens::out_token&) const { return true; }
	bool operator()(const lex::tokens::override_token&) const { return true; }
	bool operator()(const lex::tokens::package_token&) const { return true; }
	bool operator()(const lex::tokens::private_token&) const { return true; }
	bool operator()(const lex::tokens::protected_token&) const { return true; }
	bool operator()(const lex::tokens::public_token&) const { return true; }
	bool operator()(const lex::tokens::readonly_token&) const { return true; }
	bool operator()(const lex::tokens::require_token&) const { return true; }
	bool operator()(const lex::tokens::return_token&) const { return true; }
	bool operator()(const lex::tokens::satisfies_token&) const { return true; }
	bool operator()(const lex::tokens::set_token&) const { return true; }
	bool operator()(const lex::tokens::static_token&) const { return true; }
	bool operator()(const lex::tokens::string_token&) const { return true; }
	bool operator()(const lex::tokens::super_token&) const { return true; }
	bool operator()(const lex::tokens::switch_token&) const { return true; }
	bool operator()(const lex::tokens::symbol_token&) const { return true; }
	bool operator()(const lex::tokens::this_token&) const { return true; }
	bool operator()(const lex::tokens::throw_token&) const { return true; }
	bool operator()(const lex::tokens::true_token&) const { return true; }
	bool operator()(const lex::tokens::try_token&) const { return true; }
	bool operator()(const lex::tokens::type_token&) const { return true; }
	bool operator()(const lex::tokens::typeof_token&) const { return true; }
	bool operator()(const lex::tokens::undefined_token&) const { return true; }
	bool operator()(const lex::tokens::unique_token&) const { return true; }
	bool operator()(const lex::tokens::unknown_token&) const { return true; }
	bool operator()(const lex::tokens::using_token&) const { return true; }
	bool operator()(const lex::tokens::var_token&) const { return true; }
	bool operator()(const lex::tokens::void_token&) const { return true; }
	bool operator()(const lex::tokens::while_token&) const { return true; }
	bool operator()(const lex::tokens::with_token&) const { return true; }
	bool operator()(const lex::tokens::yield_token&) const { return true; }

	bool operator()(const lex::tokens::basic_token&) const { return false; }
};

}  // namespace

bool can_be_property_name(const lex::token& token) {
	return token.visit(property_name_visitor{});
}

namespace {

struct expression_start_visitor {
	bool operator()(const lex::tokens::identifier_token&) const { return true; }
	bool operator()(const lex::tokens::constant_value_token&) const { return true; }
	bool operator()(const lex::tokens::regex_token&) const { return true; }
	bool operator()(const lex::tokens::true_token&) const { return true; }
	bool operator()(const lex::tokens::false_token&) const { return true; }
	bool operator()(const lex::tokens::null_token&) const { return true; }
	bool operator()(const lex::tokens::undefined_token&) const { return true; }
	bool operator()(const lex::tokens::this_token&) const { return true; }
	bool operator()(const lex::tokens::super_token&) const { return true; }
	bool operator()(const lex::tokens::open_paren_token&) const { return true; }
	bool operator()(const lex::tokens::open_bracket_token&) const { return true; }
	bool operator()(const lex::tokens::open_brace_token&) const { return true; }
	bool operator()(const lex::tokens::interpolated_string_start_token&) const {
		return true;
	}
	bool operator()(const lex::tokens::function_token&) const { return true; }
	bool operator()(const lex::tokens::class_token&) const { return true; }
	bool operator()(const lex::tokens::new_token&) const { return true; }
	bool operator()(const lex::tokens::import_token&) const { return true; }
	bool operator()(const lex::tokens::yield_token&) const { return true; }
	bool operator()(const lex::tokens::await_token&) const { return true; }
	bool operator()(const lex::tokens::delete_token&) const { return true; }
	bool operator()(const lex::tokens::typeof_token&) const { return true; }
	bool operator()(const lex::tokens::void_token&) const { return true; }
	bool operator()(const lex::tokens::plus_token&) const { return true; }
	bool operator()(const lex::tokens::minus_token&) const { return true; }
	bool operator()(const lex::tokens::tilde_token&) const { return true; }
	bool operator()(const lex::tokens::exclamation_token&) const { return true; }
	bool operator()(const lex::tokens::double_plus_token&) const { return true; }
	bool operator()(const lex::tokens::double_minus_token&) const {
		return true;
	}
	bool operator()(const lex::tokens::less_token&) const { return true; }
	bool operator()(const lex::tokens::at_token&) const { return true; }
	bool operator()(const lex::tokens::basic_token&) const { return false; }
};

}  // namespace

bool is_start_of_expression(const lex::token& token) {
	// Contextual keywords double as identifier expressions.
	if (can_be_identifier(token)) return true;
	return token.visit(expression_start_visitor{});
}

lex::token split_first_greater(parser& p, const lex::token& token) {
	const auto& loc = token.location();
	if (token.is<lex::tokens::double_greater_token>()) {
		p.substitute_current(
			lex::make_token<lex::tokens::greater_token>(loc + 1));
	} else if (token.is<lex::tokens::triple_greater_token>()) {
		p.substitute_current(
			lex::make_token<lex::tokens::double_greater_token>(loc + 1));
	} else if (token.is<lex::tokens::greater_eq_token>()) {
		p.substitute_current(lex::make_token<lex::tokens::eq_token>(loc + 1));
	} else if (token.is<lex::tokens::double_greater_eq_token>()) {
		p.substitute_current(
			lex::make_token<lex::tokens::greater_eq_token>(loc + 1));
	} else if (token.is<lex::tokens::triple_greater_eq_token>()) {
		p.substitute_current(
			lex::make_token<lex::tokens::double_greater_eq_token>(loc + 1));
	} else {
		return {};
	}
	return lex::make_token<lex::tokens::greater_token>(loc);
}

}  // namespace tscc::parse::state::detail
