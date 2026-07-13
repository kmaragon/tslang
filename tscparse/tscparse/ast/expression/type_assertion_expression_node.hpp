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
#include "../type/type_definition.hpp"
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for `expr as T`, `expr as const`, and `expr satisfies T`
 *
 * The keyword token (`as`/`satisfies`) is the discriminant. For
 * `as const` the type slot is null and const_keyword() is set. The
 * angle-bracket form (`<T>expr`) has an empty keyword and engages
 * is_angle_assertion() — it is unambiguous in .ts sources (JSX lives
 * in the excluded .tsx flavor).
 */
class type_assertion_expression_node final : public expression_node {
public:
	type_assertion_expression_node(
		std::unique_ptr<const expression_node> expression, lex::token keyword,
		std::unique_ptr<const type_definition> type);

	type_assertion_expression_node(
		std::unique_ptr<const expression_node> expression, lex::token keyword,
		lex::token const_keyword);

	/**
	 * \brief Construct the angle-bracket form (`<T>expr`)
	 */
	type_assertion_expression_node(
		lex::token less_than, std::unique_ptr<const type_definition> type,
		lex::token greater_than,
		std::unique_ptr<const expression_node> expression);

	expression_node::kind expression_kind() const noexcept override {
		return kind::type_assertion;
	}

	/**
	 * \brief Get the asserted expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

	/**
	 * \brief Get the `as` or `satisfies` keyword token
	 */
	[[nodiscard]] const lex::token& keyword() const noexcept {
		return keyword_;
	}

	/**
	 * \brief Get the target type, or nullptr for `as const`
	 */
	[[nodiscard]] const type_definition* type() const noexcept {
		return type_.get();
	}

	/**
	 * \brief Get the `const` token of an `as const` assertion
	 */
	[[nodiscard]] const lex::token& const_keyword() const noexcept {
		return const_;
	}

	/**
	 * \brief Whether this is the angle-bracket form (`<T>expr`)
	 */
	[[nodiscard]] bool is_angle_assertion() const noexcept {
		return static_cast<bool>(angle_less_);
	}

private:
	std::unique_ptr<const expression_node> expression_;
	lex::token keyword_;
	std::unique_ptr<const type_definition> type_;
	lex::token const_;
	lex::token angle_less_;
	lex::token angle_greater_;
};

}  // namespace tscc::parse::ast
