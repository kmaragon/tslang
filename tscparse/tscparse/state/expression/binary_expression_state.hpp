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
#include <optional>
#include <tsclex/token.hpp>
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/expression/expression_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses binary expressions by precedence climbing
 *
 * Parses the unary level, then folds operators with precedence at or
 * above min_precedence, pushing a higher-minimum instance for each
 * right-hand side (same minimum for the right-associative `**`).
 *
 * Precedence mirrors Microsoft's getBinaryOperatorPrecedence:
 * `??` 4, `||` 5, `&&` 6, `|` 7, `^` 8, `&` 9, equality 10,
 * relational / `instanceof` / `in` / `as` / `satisfies` 11,
 * shifts 12, additive 13, multiplicative 14, `**` 15.
 *
 * `as` and `satisfies` take a *type* right-hand side; `as const` is
 * the const assertion. `in` is gated by the context's allows_in.
 *
 * Grammar gates enforced here: TS5076 (`??` may not be mixed
 * unparenthesized with `&&`/`||`, reported at the expression start)
 * and TS17006 (a unary operand under `**`, reported at the unary
 * operator).
 */
class binary_expression_state : public multiline_state {
public:
	explicit binary_expression_state(ast::expression_context ctx = {},
									 int min_precedence = 0);

	/**
	 * \brief Start with an already-built leftmost base
	 */
	binary_expression_state(std::unique_ptr<const ast::expression_node> seed,
							ast::expression_context ctx,
							int min_precedence = 0);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> left_;
	lex::token op_;
	std::optional<lex::source_location> start_location_;
	int min_precedence_;
	bool init_done_ = false;
	bool left_done_ = false;
	bool type_rhs_ = false;
};

}  // namespace tscc::parse::state
