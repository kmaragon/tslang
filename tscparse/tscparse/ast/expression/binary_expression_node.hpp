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
 * \brief AST node for binary expressions (`a + b`, `a in b`, `a, b`)
 *
 * The operator token is the discriminant; the comma operator uses this
 * node as well, mirroring Microsoft's BinaryExpression shape.
 */
class binary_expression_node final : public expression_node {
public:
	binary_expression_node(std::unique_ptr<const expression_node> left,
						   lex::token op,
						   std::unique_ptr<const expression_node> right);

	expression_node::kind expression_kind() const noexcept override {
		return kind::binary;
	}

	/**
	 * \brief Get the left operand
	 */
	[[nodiscard]] const expression_node& left() const noexcept {
		return *left_;
	}

	/**
	 * \brief Get the operator token
	 */
	[[nodiscard]] const lex::token& op() const noexcept { return op_; }

	/**
	 * \brief Get the right operand
	 */
	[[nodiscard]] const expression_node& right() const noexcept {
		return *right_;
	}

private:
	std::unique_ptr<const expression_node> left_;
	lex::token op_;
	std::unique_ptr<const expression_node> right_;
};

}  // namespace tscc::parse::ast
