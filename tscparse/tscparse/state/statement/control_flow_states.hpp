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
#include "../../ast/statement/if_statement_node.hpp"
#include "../../ast/statement/loop_statement_nodes.hpp"
#include "../../ast/statement/statement_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses `if (cond) then [else otherwise]` after the keyword
 */
class if_statement_state : public parser_state {
public:
	if_statement_state(lex::token if_keyword, ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::if_statement_node> node_;
	ast::statement_context ctx_;
	bool condition_done_ = false;
	bool then_done_ = false;
	bool else_seen_ = false;
};

/**
 * \brief Parses `while (cond) body` after the keyword
 */
class while_statement_state : public parser_state {
public:
	while_statement_state(lex::token while_keyword,
						  ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::while_statement_node> node_;
	ast::statement_context ctx_;
	bool condition_done_ = false;
};

/**
 * \brief Parses `do body while (cond);` after the keyword
 *
 * The terminating semicolon is optional — do-while is the one place
 * ECMAScript inserts it unconditionally.
 */
class do_statement_state : public parser_state {
public:
	do_statement_state(lex::token do_keyword, ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::do_statement_node> node_;
	ast::statement_context ctx_;
	bool body_done_ = false;
	bool while_seen_ = false;
	bool condition_done_ = false;
	bool close_seen_ = false;
};

/**
 * \brief Parses all three `for` forms after the keyword
 *
 * The init clause parses with `in` disallowed; the token after it
 * picks the form: `;` → classic, `in`/`of` → enumeration. A
 * `var`/`let`/`const` init parses as a declaration (semicolon-less
 * mode); the target's assignability is a later-pass concern.
 *
 * `for await (... of ...)` records the `await`; whether the enclosing
 * context is async is a later pass's concern (modules allow it at the
 * top level anyway).
 */
class for_statement_state : public parser_state {
public:
	for_statement_state(lex::token for_keyword, ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::for_statement_node> node_;
	ast::statement_context ctx_;
	bool open_seen_ = false;
	bool init_done_ = false;
	bool head_done_ = false;
	bool condition_done_ = false;
	bool update_done_ = false;
	bool source_done_ = false;
	bool body_pushed_ = false;
};

}  // namespace tscc::parse::state
