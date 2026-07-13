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
#include "../../ast/expression/array_literal_expression_node.hpp"
#include "../../ast/expression/expression_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses an array literal after the `[`
 *
 * Elements are assignment expressions; a bare `,` records an elision
 * (null element), `...` wraps a spread element, and a trailing comma
 * adds nothing.
 */
class array_literal_state : public parser_state {
public:
	array_literal_state(lex::token open_bracket, ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::array_literal_expression_node> node_;
	ast::expression_context ctx_;
	lex::token ellipsis_;
	bool elem_filled_ = false;
};

}  // namespace tscc::parse::state
