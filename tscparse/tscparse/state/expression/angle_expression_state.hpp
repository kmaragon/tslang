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
#include <vector>
#include <tsclex/token.hpp>
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../../ast/type/type_parameter_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Resolves `<` at expression start: generic arrow vs assertion
 *
 * In .ts sources (JSX excluded) a leading `<` is either a generic
 * arrow head (`<T>(x: T) => x`) or an angle type assertion
 * (`<T>expr`). The arrow reading is speculative: a type *parameter*
 * list, then a `(`-head that must resolve to an arrow. When any of
 * that fails, the parser replays the tokens and the assertion mode
 * (chosen via speculation_failed()) parses `<` Type `>` UnaryExpr.
 */
class angle_expression_state : public parser_state {
public:
	enum class mode { arrow_speculation, assertion };

	angle_expression_state(const lex::token& less, ast::expression_context ctx,
						   mode parse_mode);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	lex::token less_;
	ast::expression_context ctx_;
	mode mode_;
	// Arrow speculation scratch.
	std::vector<std::unique_ptr<const ast::type_parameter_node>>
		type_parameters_;
	lex::token greater_;
	bool list_pushed_ = false;
	bool list_done_ = false;
	bool head_pushed_ = false;
	std::unique_ptr<ast::ast_node> held_arrow_;
	bool abort_pending_ = false;
	// Assertion scratch.
	std::unique_ptr<const ast::type_definition> type_;
	bool type_pushed_ = false;
	bool operand_pushed_ = false;
};

}  // namespace tscc::parse::state
