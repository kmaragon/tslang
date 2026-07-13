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
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/expression/expression_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a conditional (ternary) expression
 *
 * Parses the binary level, then folds `? t : f` with both branches at
 * assignment level (right-associative). The true branch sets the
 * in_conditional_true_branch context flag for the paren-cover `:`
 * disambiguation.
 */
class conditional_expression_state : public multiline_state {
public:
	explicit conditional_expression_state(ast::expression_context ctx = {});

	/**
	 * \brief Start with an already-built leftmost base
	 */
	conditional_expression_state(
		std::unique_ptr<const ast::expression_node> seed,
		ast::expression_context ctx);

	/**
	 * \brief Start with the condition and the `?` already consumed
	 *
	 * Used by paren_or_arrow_state when an `identifier ?` capture
	 * resolves to a ternary rather than an optional parameter.
	 */
	conditional_expression_state(
		std::unique_ptr<const ast::expression_node> condition,
		lex::token question, ast::expression_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> condition_;
	std::unique_ptr<const ast::expression_node> when_true_;
	lex::token question_;
	lex::token colon_;
	bool init_done_ = false;
	bool condition_done_ = false;
	bool true_done_ = false;
};

}  // namespace tscc::parse::state
