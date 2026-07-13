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
#include "../../ast/expression/expression_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses an expression statement with automatic semicolon insertion
 *
 * The expression parses at the comma (sequence) level. The statement
 * ends at an explicit `;`, or by ASI when the next token is on a new
 * line, is `}`, or the input ends; anything else is TS1005.
 */
class expression_statement_state : public parser_state {
public:
	expression_statement_state() = default;

	/**
	 * \brief Start with an already-built leftmost expression base
	 *
	 * Used by the label and `let` disambiguations once a captured
	 * identifier turns out to begin a plain expression statement.
	 */
	explicit expression_statement_state(
		std::unique_ptr<const ast::expression_node> seed);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> expression_;
	bool init_done_ = false;
	bool expression_done_ = false;
};

}  // namespace tscc::parse::state
