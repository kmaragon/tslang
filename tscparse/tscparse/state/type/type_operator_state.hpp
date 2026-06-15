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
#include <string>
#include <tsclex/token.hpp>
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Handles prefix type operators (`keyof`, `readonly`, `unique`)
 *
 * When the first token is an operator keyword, recurses into another
 * type_operator_state for the operand so operators chain
 * (`keyof keyof T`). Otherwise passes through to the postfix level.
 * Operand legality is validated when the operand completes:
 * `readonly` requires an array or tuple literal operand (TS1354) and
 * `unique` requires the `symbol` keyword (TS1005).
 */
class type_operator_state : public multiline_state {
public:
	explicit type_operator_state(ast::type_context ctx);

	/**
	 * \brief Start with an already-consumed first identifier
	 *
	 * The identifier cannot have been an operator keyword, so this
	 * passes straight through to a pre-seeded postfix level.
	 */
	type_operator_state(lex::token first_segment, ast::type_context ctx);

	/**
	 * \brief Start with a pre-built base type
	 *
	 * Passes straight through to a pre-seeded postfix level.
	 */
	type_operator_state(std::unique_ptr<const ast::type_definition> base,
						ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	lex::token seed_;
	std::unique_ptr<const ast::type_definition> node_seed_;
	lex::token operator_token_;
	lex::source_location operand_location_;
	std::string operand_text_;
	bool operand_started_ = false;
};

}  // namespace tscc::parse::state
