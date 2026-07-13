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
#include "../../ast/statement/try_statement_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses `try { } [catch [( name [: T] )] { }] [finally { }]`
 *
 * Missing both catch and finally is TS1472.
 */
class try_statement_state : public parser_state {
public:
	try_statement_state(lex::token try_keyword, ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::try_statement_node> node_;
	ast::statement_context ctx_;
	bool try_done_ = false;
	bool in_catch_head_ = false;
	bool catch_binding_done_ = false;
	bool expecting_catch_pattern_ = false;
	bool expecting_catch_type_ = false;
	bool catch_pending_block_ = false;
	bool catch_done_ = false;
	bool finally_pending_block_ = false;
};

}  // namespace tscc::parse::state
