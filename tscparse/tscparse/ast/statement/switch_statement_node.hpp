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
#include <vector>
#include <tsclex/token.hpp>
#include "../expression/expression_node.hpp"
#include "statement_node.hpp"

namespace tscc::parse::state {
class switch_statement_state;
}

namespace tscc::parse::ast {

/**
 * \brief One `case expr:` or `default:` clause and its statements
 */
struct case_clause {
	/// The `case` or `default` keyword
	lex::token keyword;
	/// The tested expression; null for `default`
	std::unique_ptr<const expression_node> test;
	/// The `:` after the clause head
	lex::token colon;
	/// The clause statements
	std::vector<std::unique_ptr<const ast_node>> statements;
};

/**
 * \brief AST node for `switch (expr) { case ...: ... }`
 */
class switch_statement_node final : public statement_node {
public:
	explicit switch_statement_node(lex::token switch_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::switch_statement;
	}

	/**
	 * \brief Get the discriminant expression
	 */
	[[nodiscard]] const expression_node& discriminant() const noexcept {
		return *discriminant_;
	}

	/**
	 * \brief Get the clauses in source order
	 */
	[[nodiscard]] const std::vector<case_clause>& clauses() const noexcept {
		return clauses_;
	}

private:
	friend class state::switch_statement_state;

	lex::token switch_;
	lex::token open_paren_;
	std::unique_ptr<const expression_node> discriminant_;
	lex::token close_paren_;
	lex::token open_brace_;
	std::vector<case_clause> clauses_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
