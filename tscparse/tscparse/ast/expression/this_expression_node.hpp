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
 * \brief AST node for `this` expressions
 */
class this_expression_node final : public expression_node {
public:
	explicit this_expression_node(lex::token this_keyword);

	expression_node::kind expression_kind() const noexcept override {
		return kind::this_expr;
	}

	/**
	 * \brief Get the `this` keyword token
	 */
	[[nodiscard]] const lex::token& this_keyword() const noexcept {
		return this_;
	}

private:
	lex::token this_;
};

/**
 * \brief AST node for `super` expressions
 *
 * Only legal as the base of a member access or call inside class
 * members; that restriction is enforced by later passes.
 */
class super_expression_node final : public expression_node {
public:
	explicit super_expression_node(lex::token super_keyword);

	expression_node::kind expression_kind() const noexcept override {
		return kind::super_expr;
	}

	/**
	 * \brief Get the `super` keyword token
	 */
	[[nodiscard]] const lex::token& super_keyword() const noexcept {
		return super_;
	}

private:
	lex::token super_;
};

}  // namespace tscc::parse::ast
