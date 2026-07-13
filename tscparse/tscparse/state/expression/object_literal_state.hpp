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
#include "../../ast/expression/object_literal_expression_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses an object literal after the `{`
 *
 * Members are comma-separated (a `;` is TS1005 "',' expected"):
 * - `name: value` properties and `name` shorthands (keywords, string
 *   and numeric literals, and `[expr]` computed names included)
 * - `{ a = 1 }` shorthand cover initializers (destructuring targets)
 * - `...expr` spreads
 * - `[async] [*] name() { }` methods and `get`/`set` accessors,
 *   reusing the class member tails
 */
class object_literal_state : public parser_state {
public:
	object_literal_state(lex::token open_brace, ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	state_result begin_method();
	state_result begin_accessor(const lex::token& first);

	std::unique_ptr<ast::object_literal_expression_node> node_;
	ast::expression_context ctx_;
	lex::token pending_ellipsis_;
	lex::token async_keyword_;
	lex::token accessor_keyword_;
	lex::token asterisk_;
	std::optional<ast::property_name> pending_name_;
	lex::token pending_colon_;
	lex::token pending_eq_;
	// Computed-name scratch.
	lex::token open_bracket_;
	std::unique_ptr<const ast::expression_node> computed_name_expression_;
	bool computed_expression_pushed_ = false;
	std::unique_ptr<ast::class_method_node> method_;
	std::unique_ptr<ast::class_accessor_node> accessor_node_;
	bool tail_pushed_ = false;
	bool value_pushed_ = false;
	bool initializer_pushed_ = false;
	bool member_filled_ = false;
};

}  // namespace tscc::parse::state
