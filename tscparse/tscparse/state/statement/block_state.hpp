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
#include "../../ast/statement/block_statement_node.hpp"
#include "../../ast/statement/statement_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a block statement after the `{`
 *
 * Children dispatch through statement_visitor: statements plus the
 * block-legal declarations (function, class, interface, type, enum,
 * var/let/const) — but not import/export/declare/namespace.
 */
class block_state : public parser_state {
public:
	block_state(lex::token open_brace, ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::block_statement_node> node_;
	ast::statement_context ctx_;
};

/**
 * \brief Parses exactly one statement (an `if`/loop body)
 *
 * Dispatches through statement_visitor on the first token, forwards
 * the completed statement to its owner. Sets single_statement on the
 * context so a lexical declaration here reports TS1156 (`var` and
 * function declarations remain legal, matching Microsoft).
 */
class statement_body_state : public parser_state {
public:
	explicit statement_body_state(ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::statement_context ctx_;
};

/**
 * \brief Completes an empty statement whose `;` was already consumed
 */
class empty_statement_state : public parser_state {
public:
	explicit empty_statement_state(lex::token semicolon);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	lex::token semicolon_;
};

/**
 * \brief Parses `debugger;` after the keyword
 */
class debugger_statement_state : public parser_state {
public:
	explicit debugger_statement_state(lex::token debugger_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	lex::token debugger_;
};

}  // namespace tscc::parse::state
