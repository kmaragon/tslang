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
 * \brief Parses unary and update expressions
 *
 * Prefix `+ - ! ~ typeof void delete await` and `++ --` recurse into
 * this level; anything else parses the left-hand-side chain, followed
 * by an optional same-line postfix `++`/`--`.
 *
 * `await` is treated as an operator unconditionally — TSCC parses
 * modules, where top-level await is legal and `await` is reserved.
 * `yield` never reaches this level: assignment_expression_state owns
 * it (yield is reserved in modules, so no context tracking is needed).
 */
class unary_expression_state : public multiline_state {
public:
	explicit unary_expression_state(ast::expression_context ctx = {});

	/**
	 * \brief Start with an already-built leftmost base
	 */
	unary_expression_state(std::unique_ptr<const ast::expression_node> seed,
						   ast::expression_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> node_seed_;
	std::unique_ptr<const ast::expression_node> operand_;
	lex::token op_;
	bool update_ = false;
	bool init_done_ = false;
	bool operand_done_ = false;
};

}  // namespace tscc::parse::state
