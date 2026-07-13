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

namespace tscc::parse::state::detail {
struct binding_pattern_reread;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for non-null assertions (`expr!`)
 */
class non_null_expression_node final : public expression_node {
public:
	non_null_expression_node(std::unique_ptr<const expression_node> expression,
							 lex::token exclamation);

	expression_node::kind expression_kind() const noexcept override {
		return kind::non_null;
	}

	/**
	 * \brief Get the asserted expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

private:
	std::unique_ptr<const expression_node> expression_;
	lex::token exclamation_;
};

/**
 * \brief AST node for spread elements (`...expr`)
 *
 * Appears in array literals, call arguments, and object literals.
 */
class spread_element_expression_node final : public expression_node {
public:
	spread_element_expression_node(
		lex::token ellipsis, std::unique_ptr<const expression_node> expression);

	expression_node::kind expression_kind() const noexcept override {
		return kind::spread;
	}

	/**
	 * \brief Get the `...` token
	 */
	[[nodiscard]] const lex::token& ellipsis() const noexcept {
		return ellipsis_;
	}

	/**
	 * \brief Get the spread expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

private:
	/// Re-reads `[...rest]` covers as rest binding elements.
	friend struct state::detail::binding_pattern_reread;

	lex::token ellipsis_;
	std::unique_ptr<const expression_node> expression_;
};

}  // namespace tscc::parse::ast
