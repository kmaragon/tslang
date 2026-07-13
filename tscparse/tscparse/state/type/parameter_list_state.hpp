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
#include "../../ast/parameter_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a signature parameter list `(a: T, b?: U, ...rest: V[])`
 *
 * Entered after the opening `(` has been consumed. Pushes
 * parameter_state for each entry; allows an empty list and a trailing
 * comma. Stores results into the owner's parameter vector and
 * closing-paren token slot, then completes with nullptr.
 */
class parameter_list_state : public parser_state {
public:
	parameter_list_state(
		std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
		lex::token* close_paren, ast::type_context ctx,
		bool allow_initializers = false);

	/**
	 * \brief Start with the first parameter's name already consumed
	 *
	 * Used by type_paren_or_function_state when an identifier was
	 * captured before paren-vs-function-type disambiguation resolved
	 * to a function type.
	 */
	parameter_list_state(
		std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
		lex::token* close_paren, lex::token first_name,
		ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::vector<std::unique_ptr<const ast::parameter_node>>* parameters_;
	lex::token* close_paren_;
	ast::type_context ctx_;
	lex::token first_name_;
	bool allow_initializers_ = false;
	bool init_done_ = false;
	bool need_separator_ = false;
};

}  // namespace tscc::parse::state
