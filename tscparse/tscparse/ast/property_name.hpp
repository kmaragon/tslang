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

#include <optional>
#include <tsclex/token.hpp>
#include "qualified_name.hpp"

namespace tscc::parse::ast {

/**
 * \brief The bracketed portion of a computed member name (`[ ... ]`)
 *
 * TypeScript admits any expression between the brackets. Until the
 * expression grammar exists, TSCC parses only the two forms that resolve
 * to a literal type: a dotted entity name (`[Symbol.iterator]`) and a
 * string/numeric literal (`["key"]`, `[0]`). The entity/literal split is
 * therefore provisional — once expressions land, is_entity_name(),
 * entity_name(), and literal() collapse into a single expression()
 * accessor over the inner subtree.
 */
class computed_property_name {
public:
	/**
	 * \brief Construct an entity-name form: `[A.B.C]`
	 */
	computed_property_name(lex::token open_bracket, qualified_name entity,
						   lex::token close_bracket);

	/**
	 * \brief Construct a literal form: `["key"]`, `[0]`
	 */
	computed_property_name(lex::token open_bracket, lex::token literal,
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
	 * \brief Whether the bracketed content is a dotted entity name
	 *        rather than a literal
	 */
	[[nodiscard]] bool is_entity_name() const noexcept;

	/**
	 * \brief Get the dotted entity name (valid only when is_entity_name();
	 *        empty otherwise)
	 */
	[[nodiscard]] const qualified_name& entity_name() const noexcept;

	/**
	 * \brief Get the literal token (valid only when !is_entity_name();
	 *        a falsy token otherwise)
	 */
	[[nodiscard]] const lex::token& literal() const noexcept;

private:
	lex::token open_bracket_;
	lex::token close_bracket_;
	qualified_name entity_name_;
	lex::token literal_;
	bool is_entity_;
};

/**
 * \brief A type member's name: a plain property name or a computed one
 *
 * Mirrors TypeScript's PropertyName. A non-computed name is a single
 * token whose own type distinguishes the identifier form (`foo`, plus
 * keyword names like `type`), the string-literal form (`"foo"`), and the
 * numeric-literal form (`0`) — inspect token() rather than a redundant
 * enum. A computed name carries the brackets and their inner content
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
