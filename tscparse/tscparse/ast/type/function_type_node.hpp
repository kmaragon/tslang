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
#include <vector>
#include <tsclex/token.hpp>
#include "../parameter_node.hpp"
#include "type_definition.hpp"
#include "type_parameter_node.hpp"

namespace tscc::parse::state {
class function_type_state;
class type_paren_or_function_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for function types (`(a: T) => R`, `<T>(a: T) => R`)
 *
 * The parameter list may be empty and individual parameters may be
 * unannotated. Type parameters are empty for non-generic function
 * types.
 */
class function_type_node final : public type_definition {
	friend class ::tscc::parse::state::function_type_state;
	friend class ::tscc::parse::state::type_paren_or_function_state;

public:
	function_type_node();

	type_definition::kind type_kind() const noexcept override {
		return kind::function_type;
	}

	/**
	 * \brief Get the type parameters (empty for non-generic types)
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept;

	/**
	 * \brief Get the parameters
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept;

	/**
	 * \brief Get the `=>` token
	 */
	[[nodiscard]] const lex::token& arrow() const noexcept;

	/**
	 * \brief Get the return type
	 */
	[[nodiscard]] const type_definition& return_type() const noexcept;

private:
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token arrow_;
	std::unique_ptr<const type_definition> return_type_;
};

}  // namespace tscc::parse::ast
