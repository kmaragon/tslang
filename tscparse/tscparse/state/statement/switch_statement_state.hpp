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
#include "../../ast/statement/statement_context.hpp"
#include "../../ast/statement/switch_statement_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses `switch (expr) { case c: ... default: ... }`
 *
 * Clause statements dispatch through statement_visitor with `break`
 * legal. A statement before the first clause is TS1130 ("'case' or
 * 'default' expected" is TS1005-adjacent; Microsoft reports TS1005
 * "'case' expected" — expected_token covers it).
 */
class switch_statement_state : public parser_state {
public:
	switch_statement_state(lex::token switch_keyword,
						   ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::switch_statement_node> node_;
	ast::statement_context ctx_;
	bool discriminant_done_ = false;
	bool body_open_ = false;
	bool clause_test_pending_ = false;
	bool clause_open_ = false;
};

}  // namespace tscc::parse::state
