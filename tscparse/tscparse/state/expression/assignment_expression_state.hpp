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
#include "../../ast/expression/expression_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses an assignment expression
 *
 * Parses the conditional level, then:
 * - an assignment operator makes the result the target of a
 *   right-associative assignment;
 * - `=>` after a bare identifier (same line) begins an arrow function
 *   whose single parameter is that identifier. Parenthesized arrow
 *   heads are handled by paren_or_arrow_state at the primary level.
 */
class assignment_expression_state : public multiline_state {
public:
	explicit assignment_expression_state(ast::expression_context ctx = {});

	/**
	 * \brief Start with an already-built leftmost base
	 *
	 * Used by paren_or_arrow_state when an item captured as lookahead
	 * turns out to begin an expression; the base is forwarded down the
	 * ladder so calls, operators, and assignments all apply.
	 */
	assignment_expression_state(std::unique_ptr<const ast::expression_node> seed,
								ast::expression_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> lhs_;
	lex::token op_;
	lex::token yield_;
	lex::token yield_asterisk_;
	std::unique_ptr<ast::arrow_function_expression_node> arrow_;
	bool init_done_ = false;
	bool lhs_done_ = false;
	bool yield_operand_pushed_ = false;
};

}  // namespace tscc::parse::state
