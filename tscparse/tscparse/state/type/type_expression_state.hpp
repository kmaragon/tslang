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
#include "../../ast/type/conditional_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Entry point for parsing type expressions (conditional level)
 *
 * Parses the union level, then checks for `extends` to form a
 * conditional type `A extends B ? C : D`. Per Microsoft's grammar, no
 * line break is permitted before `extends`, the extends clause itself
 * disallows nested conditionals (parenthesize to nest), and `infer`
 * declarations become legal inside the extends clause.
 */
class type_expression_state : public multiline_state {
public:
	explicit type_expression_state(ast::type_context ctx = {});

	/**
	 * \brief Start with an already-consumed first identifier
	 *
	 * Used when a caller has consumed an identifier as lookahead (e.g.
	 * tuple element label disambiguation) and determined it begins a
	 * bare type. The identifier is forwarded down the precedence ladder
	 * so unions, intersections, generics, and postfix forms all apply.
	 */
	type_expression_state(lex::token first_segment, ast::type_context ctx);

	/**
	 * \brief Start with a pre-built base type as the leftmost operand
	 *
	 * Used by paren-vs-function disambiguation when the inner node was
	 * constructed directly; the rest of the ladder (postfix, unions,
	 * conditionals) continues from it.
	 */
	type_expression_state(std::unique_ptr<const ast::type_definition> base,
						  ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	std::optional<state_result> on_eof() override;

private:
	/// Resets the per-column flags: every type_expression_state starts a
	/// fresh precedence column, so union/intersection constituent flags
	/// and operator-operand restrictions from the enclosing column do
	/// not apply.
	void reset_column_flags() noexcept;

	ast::type_context ctx_;
	lex::token seed_;
	std::unique_ptr<const ast::type_definition> node_seed_;
	std::unique_ptr<const ast::type_definition> check_;
	std::unique_ptr<ast::conditional_type_node> conditional_;
	bool init_done_ = false;
	bool check_done_ = false;
	bool extends_done_ = false;
	bool true_done_ = false;
	bool false_done_ = false;
};

}  // namespace tscc::parse::state
