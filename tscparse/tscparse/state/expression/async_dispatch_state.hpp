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
#include <tsclex/token.hpp>
#include "../../ast/expression/arrow_function_expression_node.hpp"
#include "../../ast/expression/expression_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Resolves `async` at an expression position
 *
 * Four readings, picked by the following tokens:
 * - `async function ...` — an async function expression
 * - `async ident =>` (same line) — an async arrow
 * - `async ( ...` — the paren cover with the async head attached
 *   (arrow, or a call of a function named `async`)
 * - anything else — `async` was a plain identifier; the consumed
 *   lookahead is handed back via parser::inject_token.
 */
class async_expression_dispatch_state : public parser_state {
public:
	async_expression_dispatch_state(lex::token async_keyword,
									ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token async_;
	ast::expression_context ctx_;
	lex::token captured_ident_;
	std::unique_ptr<ast::arrow_function_expression_node> arrow_;
};

}  // namespace tscc::parse::state
