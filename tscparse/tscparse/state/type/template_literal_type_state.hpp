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
#include "../../ast/type/template_literal_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a template literal type (`` `a${T}b` ``)
 *
 * Pushed by type_primary_state on the opening backtick. The lexer
 * drives the shape: literal text arrives as chunk tokens, `${` and `}`
 * as template start/end tokens, and the closing backtick as the
 * interpolated-string end token. Each substitution parses as a full
 * type expression.
 */
class template_literal_type_state : public parser_state {
public:
	template_literal_type_state(lex::token start, ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::template_literal_type_node> node_;
	ast::type_context ctx_;
	ast::template_literal_type_node::span pending_;
	bool span_open_ = false;
};

}  // namespace tscc::parse::state
