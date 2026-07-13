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

#include <memory>
#include <vector>
#include <tsclex/token.hpp>
#include "../../ast/parameter_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../../ast/binding_pattern.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Disambiguates `(` in type position: parenthesized type vs
 *        function type
 *
 * Entered after the `(` has been consumed. The next tokens decide:
 *
 *   `)`                      → function type (empty parameter list)
 *   `...` / `this`           → function type parameters
 *   identifier then `:?,`    → function type parameters
 *   identifier then `)` then `=>` → single-parameter function type
 *   identifier then `)` then anything else → parenthesized reference
 *   identifier then other    → parenthesized type (identifier seeds
 *                              the expression ladder)
 *   anything else            → parenthesized type
 *
 * `({a}` and `([a]` speculatively parse a real binding pattern, as
 * Microsoft's lookahead does: a following `:`/`,`/`?`/`=` (or `)`
 * then `=>`) commits the function-type reading; anything else replays
 * the tokens as a parenthesized object/tuple type. Pattern defaults
 * in this signature position are TS2371 at the defaulted element.
 *
 * Mirrors Microsoft's isStartOfFunctionTypeOrConstructorType lookahead
 * without backtracking. Function resolution enforces TS1385/TS1386
 * (parenthesization in union/intersection constituents).
 */
class type_paren_or_function_state : public parser_state {
public:
	type_paren_or_function_state(lex::token open_paren, ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	/// Throws TS1385/TS1386 (or "type expected" in operator operands)
	/// when function type notation is illegal at this position.
	void check_function_allowed(const lex::source_location& location) const;

	/// Context for the parenthesized inner type: parens restore
	/// conditional and function type notation.
	[[nodiscard]] ast::type_context inner_context() const noexcept;

	ast::type_context ctx_;
	lex::token open_paren_;
	lex::token captured_name_;
	std::unique_ptr<const ast::type_definition> inner_;
	std::vector<std::unique_ptr<const ast::parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token arrow_;
	std::unique_ptr<const ast::binding_pattern> held_pattern_;
	lex::token pattern_close_paren_;
	bool paren_path_ = false;
	bool function_path_ = false;
	bool after_close_ambiguous_ = false;
	bool params_done_ = false;
	bool pattern_speculation_ = false;
	bool awaiting_arrow_after_pattern_ = false;
	bool pattern_param_pushed_ = false;
	bool return_pushed_ = false;
};

}  // namespace tscc::parse::state
