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
#include "../../ast/statement/statement_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Resolves `async` at a statement position
 *
 * `async function` is a declaration; `async:` is a label; anything
 * else re-reads `async` as an expression head (handed back via
 * parser::inject_token so the expression machinery sees it).
 */
class async_statement_dispatch_state : public parser_state {
public:
	async_statement_dispatch_state(lex::token async_keyword,
								   ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token async_;
	ast::statement_context ctx_;
};

/**
 * \brief Resolves `await` at a statement position
 *
 * `await using name` (same lines) begins an explicit-resource
 * declaration; `await using [` is an element access on the identifier
 * `using`, and anything else re-reads `await` as a unary expression
 * head (both handed back via parser::inject_token).
 */
class await_statement_dispatch_state : public parser_state {
public:
	await_statement_dispatch_state(lex::token await_keyword,
								   ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token await_;
	lex::token using_;
	ast::statement_context ctx_;
};

/**
 * \brief Consumes the `function` after `export async` (TS1005 else)
 */
class async_function_dispatch_state : public parser_state {
public:
	explicit async_function_dispatch_state(lex::token async_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token async_;
};

/**
 * \brief Resolves `import` at a statement or module-scope position
 *
 * `import(` and `import.` are expression statements (dynamic import
 * calls, `import.meta`); anything else is an import declaration —
 * illegal outside declaration scopes (TS1128 when allow_declaration
 * is false).
 */
class import_statement_dispatch_state : public parser_state {
public:
	import_statement_dispatch_state(lex::token import_keyword,
									bool allow_declaration,
									bool equals_only = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token import_;
	bool allow_declaration_;
	bool equals_only_;
};

}  // namespace tscc::parse::state
