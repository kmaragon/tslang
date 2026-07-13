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
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for parenthesized expressions (`(expr)`)
 */
class paren_expression_node final : public expression_node {
public:
	paren_expression_node(lex::token open_paren,
						  std::unique_ptr<const expression_node> expression,
						  lex::token close_paren);

	expression_node::kind expression_kind() const noexcept override {
		return kind::paren;
	}

	/**
	 * \brief Get the inner expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

private:
	lex::token open_paren_;
	std::unique_ptr<const expression_node> expression_;
	lex::token close_paren_;
};

}  // namespace tscc::parse::ast
