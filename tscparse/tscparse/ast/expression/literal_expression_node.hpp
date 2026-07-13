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

#include <tsclex/token.hpp>
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for literal expressions
 *
 * Covers string, numeric, and bigint literals (constant_value_token),
 * the keyword literals `true`, `false`, `null`, `undefined`, and
 * regular expression literals. The token's own variant is the
 * discriminant; expression_kind() distinguishes regex from the rest.
 */
class literal_expression_node final : public expression_node {
public:
	explicit literal_expression_node(lex::token literal);

	expression_node::kind expression_kind() const noexcept override;

	/**
	 * \brief Get the literal token
	 */
	[[nodiscard]] const lex::token& literal() const noexcept {
		return literal_;
	}

private:
	lex::token literal_;
};

}  // namespace tscc::parse::ast
