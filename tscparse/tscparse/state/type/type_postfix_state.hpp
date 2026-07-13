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
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Handles postfix type operations (`T[]`, `T[K]`)
 *
 * Pushes primary level for the base type, then checks for `[` to
 * apply array or indexed access suffixes.
 */
class type_postfix_state : public multiline_state {
public:
	explicit type_postfix_state(ast::type_context ctx);

	/**
	 * \brief Start with an already-consumed first identifier
	 *
	 * Used when a caller has consumed an identifier as lookahead (e.g.
	 * tuple element label disambiguation) and determined it begins a
	 * type reference. The base is parsed via a pre-seeded
	 * type_reference_state instead of the primary level.
	 */
	type_postfix_state(lex::token first_segment, ast::type_context ctx);

	/**
	 * \brief Start with a pre-built base type
	 *
	 * Used when a caller has already constructed the base node (e.g.
	 * paren-vs-function disambiguation) and wants postfix wrapping and
	 * the rest of the ladder applied.
	 */
	type_postfix_state(std::unique_ptr<const ast::type_definition> base,
					   ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	std::optional<state_result> on_eof() override;

private:
	ast::type_context ctx_;
	lex::token seed_;
	bool init_done_ = false;
	std::unique_ptr<const ast::type_definition> base_;
	std::unique_ptr<const ast::type_definition> index_;
	lex::token open_bracket_;
};

}  // namespace tscc::parse::state
