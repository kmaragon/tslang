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
#include "../expression/expression_node.hpp"
#include "statement_node.hpp"

namespace tscc::parse::state {
class if_statement_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for `if (cond) then [else otherwise]`
 */
class if_statement_node final : public statement_node {
public:
	explicit if_statement_node(lex::token if_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::if_statement;
	}

	/**
	 * \brief Get the condition expression
	 */
	[[nodiscard]] const expression_node& condition() const noexcept {
		return *condition_;
	}

	/**
	 * \brief Get the then-branch statement
	 */
	[[nodiscard]] const statement_node& then_statement() const noexcept {
		return *then_;
	}

	/**
	 * \brief Get the else-branch statement, or nullptr
	 */
	[[nodiscard]] const statement_node* else_statement() const noexcept {
		return else_.get();
	}

private:
	friend class state::if_statement_state;

	lex::token if_;
	lex::token open_paren_;
	std::unique_ptr<const expression_node> condition_;
	lex::token close_paren_;
	std::unique_ptr<const statement_node> then_;
	lex::token else_keyword_;
	std::unique_ptr<const statement_node> else_;
};

}  // namespace tscc::parse::ast
