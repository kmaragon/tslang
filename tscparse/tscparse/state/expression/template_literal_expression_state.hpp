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
#include "../../ast/expression/template_literal_expression_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a template literal expression (`` `a${x}b` ``)
 *
 * Mirrors template_literal_type_state; each substitution parses as a
 * full (comma-level) expression.
 */
class template_literal_expression_state : public parser_state {
public:
	template_literal_expression_state(lex::token start,
									  ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::template_literal_expression_node> node_;
	ast::expression_context ctx_;
	ast::template_literal_expression_node::span pending_;
	bool span_open_ = false;
};

}  // namespace tscc::parse::state
