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
#include "../../ast/export_default_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses `export default ...` after the `default` keyword
 *
 * `function` and `class` payloads parse as (possibly anonymous)
 * declarations; anything else is an assignment expression ended by
 * `;`/ASI.
 *
 * One-default-per-module (TS2528) is enforced by the module scope.
 */
class export_default_state : public parser_state {
public:
	export_default_state(lex::token export_keyword,
						 lex::token default_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::export_default_node> node_;
	bool payload_pushed_ = false;
	bool payload_done_ = false;
	bool is_declaration_ = false;
};

/**
 * \brief Parses the UMD `export as namespace Name;` after the `as`
 */
class export_as_namespace_state : public parser_state {
public:
	export_as_namespace_state(lex::token export_keyword,
							  lex::token as_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::export_as_namespace_node> node_;
	bool namespace_done_ = false;
	bool name_done_ = false;
};

}  // namespace tscc::parse::state
