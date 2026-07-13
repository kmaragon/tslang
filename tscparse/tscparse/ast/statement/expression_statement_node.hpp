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

namespace tscc::parse::ast {

/**
 * \brief AST node for expression statements (`f();`)
 *
 * The semicolon token is empty when the statement ended by automatic
 * semicolon insertion.
 */
class expression_statement_node final : public statement_node {
public:
	expression_statement_node(std::unique_ptr<const expression_node> expression,
							  lex::token semicolon);

	statement_node::kind statement_kind() const noexcept override {
		return kind::expression_statement;
	}

	/**
	 * \brief Get the statement expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

	/**
	 * \brief Get the terminating `;`, empty when inserted automatically
	 */
	[[nodiscard]] const lex::token& semicolon() const noexcept {
		return semicolon_;
	}

private:
	std::unique_ptr<const expression_node> expression_;
	lex::token semicolon_;
};

}  // namespace tscc::parse::ast
