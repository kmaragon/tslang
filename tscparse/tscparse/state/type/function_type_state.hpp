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
#include "../../ast/type/type_definition.hpp"
#include "../../ast/type/type_parameter_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses unambiguous function and constructor types
 *
 * Entered (with reprocess) when a type primary position sees a token
 * that can only begin function/constructor type notation: `<` (generic
 * function type), `new`, or `abstract` (abstract constructor type).
 * The ambiguous `(` start is handled by type_paren_or_function_state.
 * Grammar: `abstract? new? <TP>? ( Params ) => Type`.
 */
class function_type_state : public parser_state {
public:
	explicit function_type_state(ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	lex::token abstract_;
	lex::token new_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const ast::type_parameter_node>>
		type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const ast::parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token arrow_;
	bool header_done_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
};

}  // namespace tscc::parse::state
