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
#include "../ast/function_node.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a function declaration after the `function` keyword
 *
 * `function [*] name <TP>? ( params ) [: R] { body }`. Without a
 * body, `;`/ASI ends an overload signature (implementation adjacency
 * is a later-pass concern). Parameter initializers are legal; the
 * body allows `return`.
 *
 * The `async` modifier arrives through the two-token constructor;
 * anonymous forms (`export default function () {}`, function
 * expressions) set allow_anonymous.
 */
class function_state : public parser_state {
public:
	/**
	 * \brief Start after the `function` keyword
	 *
	 * \param allow_anonymous whether the name may be omitted (function
	 *        expressions, and `export default function` later)
	 * \param ambient whether this is an ambient declaration — a body is
	 *        then TS1183 at its `{`
	 */
	explicit function_state(lex::token function_keyword,
							bool allow_anonymous = false,
							bool ambient = false);

	/**
	 * \brief Start with a preceding `async` modifier
	 */
	function_state(lex::token async_keyword, lex::token function_keyword,
				   bool allow_anonymous);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	std::unique_ptr<ast::function_node> node_;
	bool allow_anonymous_ = false;
	bool ambient_ = false;
	bool name_done_ = false;
	bool type_params_done_ = false;
	bool params_started_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
	bool return_done_ = false;
	bool body_pushed_ = false;
};

}  // namespace tscc::parse::state
