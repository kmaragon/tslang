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
#include "../../ast/type/infer_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses infer declarations: `infer T`, `infer T extends U`
 *
 * Entered after the `infer` keyword has been consumed (legality is
 * gated by type_context::allows_infer at the operator level). The
 * optional constraint after `extends` disallows nested conditionals,
 * matching Microsoft's grammar.
 *
 * When the constraint is followed by `?` in a context where conditional
 * types are allowed (i.e. inside parentheses), the constraint re-binds
 * as the extends clause of the enclosing conditional and the infer
 * completes bare — see parser::rebound_extends_clause.
 */
class infer_type_state : public multiline_state {
public:
	infer_type_state(const lex::token& infer_keyword, ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	std::optional<state_result> on_eof() override;

private:
	ast::type_context ctx_;
	std::unique_ptr<ast::infer_type_node> node_;
	bool name_done_ = false;
	bool constraint_pushed_ = false;
	bool constraint_done_ = false;
};

}  // namespace tscc::parse::state
