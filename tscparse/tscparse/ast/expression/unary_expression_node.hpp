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
 * \brief AST node for prefix unary expressions
 *
 * Covers `+`, `-`, `!`, `~`, `typeof`, `void`, `delete`, and `await`;
 * the operator token is the discriminant.
 */
class unary_expression_node final : public expression_node {
public:
	unary_expression_node(lex::token op,
						  std::unique_ptr<const expression_node> operand);

	expression_node::kind expression_kind() const noexcept override {
		return kind::unary;
	}

	/**
	 * \brief Get the operator token
	 */
	[[nodiscard]] const lex::token& op() const noexcept { return op_; }

	/**
	 * \brief Get the operand
	 */
	[[nodiscard]] const expression_node& operand() const noexcept {
		return *operand_;
	}

private:
	lex::token op_;
	std::unique_ptr<const expression_node> operand_;
};

/**
 * \brief AST node for update expressions (`++x`, `x--`)
 */
class update_expression_node final : public expression_node {
public:
	update_expression_node(lex::token op,
						   std::unique_ptr<const expression_node> operand,
						   bool prefix);

	expression_node::kind expression_kind() const noexcept override {
		return kind::update;
	}

	/**
	 * \brief Get the `++`/`--` token
	 */
	[[nodiscard]] const lex::token& op() const noexcept { return op_; }

	/**
	 * \brief Get the operand
	 */
	[[nodiscard]] const expression_node& operand() const noexcept {
		return *operand_;
	}

	/**
	 * \brief Whether the operator preceded the operand
	 */
	[[nodiscard]] bool prefix() const noexcept { return prefix_; }

private:
	lex::token op_;
	std::unique_ptr<const expression_node> operand_;
	bool prefix_;
};

}  // namespace tscc::parse::ast
