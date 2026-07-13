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
#include "../../ast/statement/variable_statement_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a variable statement after its `var`/`let`/`const` keyword
 *
 * Declarators are `name [!] [: T] [= init]`, comma-separated. In
 * statement mode the list ends with `;` or ASI; in for_init mode it
 * ends (with reprocess) at the `;`, `in`, or `of` of the enclosing
 * `for` head, and initializers parse with `in` disallowed.
 *
 * `let` and `using` are contextual: when the token after them cannot
 * begin a binding, the keyword was an identifier expression and the
 * statement re-reads as an expression statement (`let = 5;`,
 * `using(x);`).
 */
class variable_statement_state : public parser_state {
public:
	enum class mode { statement, for_init };

	variable_statement_state(lex::token keyword, ast::statement_context ctx,
							 mode parse_mode = mode::statement);

	/**
	 * \brief Start an `await using` declaration
	 */
	variable_statement_state(lex::token await_keyword, lex::token using_keyword,
							 ast::statement_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	[[nodiscard]] bool keyword_is_contextual() const noexcept;

	std::unique_ptr<ast::variable_statement_node> node_;
	ast::statement_context ctx_;
	mode mode_;
	bool started_ = false;
	bool expression_fallback_ = false;
	bool pending_declarator_ = false;
	bool declarator_open_ = false;
	bool expecting_pattern_ = false;
	bool expecting_ambient_initializer_ = false;
	bool expecting_type_ = false;
	bool expecting_initializer_ = false;
};

}  // namespace tscc::parse::state
