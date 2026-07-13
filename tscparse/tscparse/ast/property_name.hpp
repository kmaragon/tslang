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
#include <optional>
#include <tsclex/token.hpp>
#include "expression/expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief The bracketed portion of a computed member name (`[ ... ]`)
 *
 * The inner content is an assignment expression, per TypeScript's
 * ComputedPropertyName production: `[Symbol.iterator]` is a member
 * access, `["key"]` a literal, `[prefix + name]` a binary expression.
 * Whether the expression resolves to a legal member key is a later
 * pass's concern.
 */
class computed_property_name {
public:
	computed_property_name(lex::token open_bracket,
						   std::unique_ptr<const expression_node> expression,
						   lex::token close_bracket);

	/**
	 * \brief Get the opening `[` token
	 */
	[[nodiscard]] const lex::token& open_bracket() const noexcept;

	/**
	 * \brief Get the closing `]` token
	 */
	[[nodiscard]] const lex::token& close_bracket() const noexcept;

	/**
	 * \brief Get the bracketed expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept;

private:
	lex::token open_bracket_;
	std::unique_ptr<const expression_node> expression_;
	lex::token close_bracket_;
};

/**
 * \brief A member's name: a plain property name or a computed one
 *
 * Mirrors TypeScript's PropertyName. A non-computed name is a single
 * token whose own type distinguishes the identifier form (`foo`, plus
 * keyword names like `type`), the string-literal form (`"foo"`), and the
 * numeric-literal form (`0`) — inspect token() rather than a redundant
 * enum. A computed name carries the brackets and the inner expression
 * (see computed_property_name).
 *
 * Check is_computed() (or the nullable computed()) first; token() is
 * meaningful only for the non-computed forms.
 */
class property_name {
public:
	/**
	 * \brief Construct a plain name from its token
	 *
	 * The token is an identifier (including normalized keyword names) or
	 * a string/numeric literal.
	 */
	explicit property_name(lex::token token);

	/**
	 * \brief Construct a computed name from its bracketed content
	 */
	explicit property_name(computed_property_name computed);

	/**
	 * \brief Whether the name was written as a computed name (`[ ... ]`)
	 */
	[[nodiscard]] bool is_computed() const noexcept;

	/**
	 * \brief Get the name token (valid only when !is_computed())
	 *
	 * The token's own type carries the identifier / string-literal /
	 * numeric-literal distinction.
	 */
	[[nodiscard]] const lex::token& token() const noexcept;

	/**
	 * \brief Get the computed name, or nullptr when the name is not
	 *        computed
	 */
	[[nodiscard]] const computed_property_name* computed() const noexcept;

private:
	lex::token token_;
	std::optional<computed_property_name> computed_;
};

}  // namespace tscc::parse::ast
