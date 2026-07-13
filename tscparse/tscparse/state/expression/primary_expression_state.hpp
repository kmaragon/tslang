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

#include <tsclex/token.hpp>
#include "../../ast/expression/expression_context.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Dispatches a primary expression on its first token
 *
 * Enumerated forms: identifiers (contextual keywords normalize, and
 * `#field` brand-check names ride the identifier path), literals
 * (string/number/bigint/regex, `true`, `false`, `null`, `undefined`),
 * `this`, `super`, parenthesized expressions and arrow heads (`(`),
 * array literals (`[`), object literals (`{`), template literals,
 * function and class expressions, `async` functions/arrows,
 * `import(...)` dynamic calls, and `import.meta`.
 *
 * `yield` is owned by assignment_expression_state and `new.target` by
 * lhs_expression_state, so neither reaches this dispatch. `<T>expr`
 * angle assertions await the speculation infrastructure; JSX is the
 * documented exclusion (needs the .tsx lexer flavor).
 */
class primary_expression_state : public multiline_state {
public:
	explicit primary_expression_state(ast::expression_context ctx = {});

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::expression_context ctx_;
};

}  // namespace tscc::parse::state
