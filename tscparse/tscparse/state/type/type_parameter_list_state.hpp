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
#include "../../ast/type/type_parameter_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a type parameter list `<T, U extends V, W = Default>`
 *
 * Entered after the opening `<` has been consumed. Pushes
 * type_parameter_state for each parameter. Expects `,` between
 * parameters and `>` to close. Stores results directly into the
 * owner's parameter vector and closing-bracket token slot, so any
 * declaration with type parameters (type aliases, interfaces, and
 * later functions/classes) can host it.
 */
class type_parameter_list_state : public parser_state {
public:
	type_parameter_list_state(
		std::vector<std::unique_ptr<const ast::type_parameter_node>>*
			parameters,
		lex::token* greater_than);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::vector<std::unique_ptr<const ast::type_parameter_node>>* parameters_;
	lex::token* greater_than_;
	bool separator_pending_ = false;
	bool init_done_ = false;
};

}  // namespace tscc::parse::state
