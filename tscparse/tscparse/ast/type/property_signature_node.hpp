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
#include "../qualified_name.hpp"
#include "type_definition.hpp"
#include "type_member_node.hpp"

namespace tscc::parse::state {
class type_property_signature_state;
class type_method_signature_state;
class property_signature_name_state;
class property_signature_question_state;
class property_signature_colon_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for a property signature: `readonly? name ?? : Type`
 */
class property_signature_node final : public type_member_node {
	friend class ::tscc::parse::state::type_property_signature_state;
	friend class ::tscc::parse::state::type_method_signature_state;
	friend class ::tscc::parse::state::property_signature_name_state;
	friend class ::tscc::parse::state::property_signature_question_state;
	friend class ::tscc::parse::state::property_signature_colon_state;

public:
	property_signature_node() = default;

	member_kind type_member_kind() const noexcept override {
		return member_kind::property_signature;
	}

	/**
	 * \brief Get the readonly modifier token if present
	 */
	[[nodiscard]] const lex::token* readonly_keyword() const noexcept;

	/**
	 * \brief Get the property name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept;

	/**
	 * \brief Get the `?` token if the property is optional
	 */
	[[nodiscard]] const lex::token* question_mark() const noexcept;

	/**
	 * \brief Whether the property has a computed name (`[A.B]: T`)
	 *
	 * For computed literal names (`["s"]: T`, `[0]: T`) the literal
	 * token is in name() and computed_name() is empty.
	 */
	[[nodiscard]] bool is_computed_name() const noexcept;

	/**
	 * \brief Get the computed entity name (empty for non-computed and
	 *        computed-literal names)
	 */
	[[nodiscard]] const qualified_name& computed_name() const noexcept;

	/**
	 * \brief Get the property type annotation (nullptr when absent)
	 */
	[[nodiscard]] const type_definition* type() const noexcept;

private:
	lex::token readonly_;
	lex::token computed_open_bracket_;
	qualified_name computed_name_;
	lex::token computed_close_bracket_;
	lex::token name_;
	lex::token question_;
	lex::token colon_;
	std::unique_ptr<const type_definition> type_;
};

}  // namespace tscc::parse::ast
