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
 * \brief AST node for identifier expressions (`foo`)
 *
 * Contextual keywords are normalized to identifier tokens before
 * construction.
 */
class identifier_expression_node final : public expression_node {
public:
	explicit identifier_expression_node(lex::token name);

	expression_node::kind expression_kind() const noexcept override {
		return kind::identifier;
	}

	/**
	 * \brief Get the identifier token
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

private:
	lex::token name_;
};

}  // namespace tscc::parse::ast
