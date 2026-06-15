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
#include <string_view>
#include <vector>
#include <tsclex/token.hpp>
#include "exportable_node.hpp"
#include "lexeme.hpp"
#include "type/object_type_node.hpp"
#include "type/type_parameter_node.hpp"
#include "type/type_reference_node.hpp"

namespace tscc::parse::state {
class interface_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for interface declarations
 *
 * Represents `interface Name<T> extends A, B.C<D> { members }` with
 * optional `declare` prefix, optional type parameters, and an optional
 * extends heritage list. The body holds the same member kinds as an
 * object type literal.
 */
class interface_node final : public exportable_node {
	friend class state::interface_state;

public:
	explicit interface_node(lex::token interface_keyword);

	kind node_kind() const noexcept override { return kind::interface_kind; }

	/**
	 * \brief Get the `declare` keyword token, if present
	 * \return Pointer to the token, or nullptr if no `declare` prefix
	 */
	[[nodiscard]] const lex::token* declare_keyword() const noexcept;

	/**
	 * \brief Get the `interface` keyword token
	 */
	[[nodiscard]] const lex::token* keyword() const noexcept;

	/**
	 * \brief Get the interface name as a lexeme
	 */
	[[nodiscard]] lexeme<std::string_view> name() const;

	/**
	 * \brief Get the type parameters
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept;

	/**
	 * \brief Get the `extends` keyword token
	 * \return Pointer to the token, or nullptr when there is no heritage
	 */
	[[nodiscard]] const lex::token* extends_keyword() const noexcept;

	/**
	 * \brief Get the heritage list (empty when there is no extends clause)
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_reference_node>>&
	heritage() const noexcept;

	/**
	 * \brief Get the interface body
	 */
	[[nodiscard]] const object_type_node& body() const noexcept;

	/**
	 * \brief Whether this is an ambient declaration (`declare` prefix present)
	 */
	[[nodiscard]] bool ambient() const noexcept;

private:
	lex::token declare_keyword_;
	lex::token interface_keyword_;
	lex::token name_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token extends_keyword_;
	std::vector<std::unique_ptr<const type_reference_node>> heritage_;
	std::unique_ptr<const object_type_node> body_;
};

}  // namespace tscc::parse::ast
