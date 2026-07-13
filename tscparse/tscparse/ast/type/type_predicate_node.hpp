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
#include <tsclex/token.hpp>
#include "../lexeme.hpp"
#include "type_definition.hpp"

namespace tscc::parse::state {
class return_type_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for type predicates in return positions
 *
 * Covers `x is T`, `this is T`, `asserts x`, and
 * `asserts x is T`. Only legal as the return type of functions,
 * methods, and call signatures.
 */
class type_predicate_node final : public type_definition {
	friend class ::tscc::parse::state::return_type_state;

public:
	type_predicate_node();

	type_definition::kind type_kind() const noexcept override {
		return kind::predicate;
	}

	/**
	 * \brief Whether this is an assertion predicate (`asserts ...`)
	 */
	[[nodiscard]] bool is_assertion() const noexcept;

	/**
	 * \brief Get the `asserts` keyword token (nullptr when absent)
	 */
	[[nodiscard]] const lex::token* asserts_keyword() const noexcept;

	/**
	 * \brief Get the tested parameter name token (identifier or `this`)
	 */
	[[nodiscard]] const lex::token& parameter_name() const noexcept;

	/**
	 * \brief Whether the parameter name is `this`
	 */
	[[nodiscard]] bool is_this() const noexcept;

	/**
	 * \brief Get the narrowed type (nullptr for bare `asserts x`)
	 */
	[[nodiscard]] const type_definition* type() const noexcept;

private:
	lex::token asserts_;
	lex::token parameter_name_;
	lex::token is_;
	std::unique_ptr<const type_definition> type_;
};

}  // namespace tscc::parse::ast
