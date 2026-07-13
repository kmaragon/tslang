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
#include "../ast_node.hpp"
#include "type_definition.hpp"

namespace tscc::parse::state {
class tuple_element_state;
class tuple_element_rest_state;
class tuple_element_after_identifier_state;
class tuple_element_after_question_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief A single tuple-type element, with optional rest/label/optional markers
 *
 * Covers all tuple element forms:
 *   Type               — bare
 *   Type?              — post-type optional
 *   ...Type            — rest
 *   name: Type         — labeled
 *   name?: Type        — labeled optional
 *   ...name: Type      — labeled rest
 *
 * Not itself a type_definition — wraps one with positional metadata.
 */
class tuple_element_node final : public ast_node {
	friend class ::tscc::parse::state::tuple_element_state;
	friend class ::tscc::parse::state::tuple_element_rest_state;
	friend class ::tscc::parse::state::tuple_element_after_identifier_state;
	friend class ::tscc::parse::state::tuple_element_after_question_state;

public:
	tuple_element_node() = default;

	ast_node::kind node_kind() const noexcept override {
		return kind::tuple_element;
	}

	/**
	 * \brief True if this element is a rest element (`...T` or `...name: T`)
	 */
	[[nodiscard]] bool is_rest() const noexcept { return bool(ellipsis_); }

	/**
	 * \brief The label token if this element is labeled; nullptr otherwise
	 */
	[[nodiscard]] const lex::token* label() const noexcept {
		return label_ ? &label_ : nullptr;
	}

	/**
	 * \brief True if the element carries the `?` optional marker
	 */
	[[nodiscard]] bool is_optional() const noexcept { return bool(question_); }

	/**
	 * \brief The element type
	 */
	[[nodiscard]] const type_definition& type() const noexcept {
		return *type_;
	}

private:
	lex::token ellipsis_;
	lex::token label_;
	lex::token question_;
	lex::token label_colon_;
	std::unique_ptr<const type_definition> type_;
};

}  // namespace tscc::parse::ast
