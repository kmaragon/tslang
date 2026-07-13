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
#include "../../ast/statement/jump_statement_nodes.hpp"
#include "../../ast/statement/statement_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses `throw expr;` after the keyword
 *
 * A line break between `throw` and the expression is TS1109 — ASI
 * would otherwise create `throw;`, which is never legal.
 */
class throw_statement_state : public parser_state {
public:
	explicit throw_statement_state(lex::token throw_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::throw_statement_node> node_;
	bool expression_done_ = false;
};

/**
 * \brief Parses `return [expr];` after the keyword
 *
 * A line break after `return` ends the statement by ASI (the famous
 * `return\nvalue` hazard).
 */
class return_statement_state : public parser_state {
public:
	explicit return_statement_state(lex::token return_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::return_statement_node> node_;
	bool expression_pushed_ = false;
	bool expression_done_ = false;
};

/**
 * \brief Parses `break [label];` / `continue [label];` after the keyword
 *
 * The label must be on the same line (ASI).
 */
class break_continue_statement_state : public parser_state {
public:
	break_continue_statement_state(lex::token keyword, bool is_break);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::break_continue_statement_node> node_;
};

/**
 * \brief Disambiguates `identifier :` labels from expression statements
 *
 * Captures the identifier; `:` on the next token makes it a label,
 * anything else re-reads it as the start of an expression statement.
 */
class labeled_or_expression_state : public parser_state {
public:
	labeled_or_expression_state(lex::token identifier,
								ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	lex::token identifier_;
	ast::statement_context ctx_;
	std::unique_ptr<ast::labeled_statement_node> node_;
};

}  // namespace tscc::parse::state
