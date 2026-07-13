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
 * \brief Entry point for full expressions (comma / sequence level)
 *
 * Parses an assignment expression, then folds further `, expr`
 * operands into left-nested comma binary nodes, mirroring Microsoft's
 * BinaryExpression shape for the comma operator. Positions where the
 * comma has a different meaning (arguments, array elements, object
 * values) push assignment_expression_state directly instead.
 */
class expression_state : public multiline_state {
public:
	explicit expression_state(ast::expression_context ctx = {});

	/**
	 * \brief Start with an already-built leftmost base
	 */
	expression_state(std::unique_ptr<const ast::expression_node> seed,
					 ast::expression_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> node_;
	lex::token comma_;
	bool init_done_ = false;
};

}  // namespace tscc::parse::state
