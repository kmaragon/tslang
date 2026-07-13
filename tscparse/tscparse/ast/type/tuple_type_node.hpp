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
#include "tuple_element_node.hpp"
#include "type_definition.hpp"

namespace tscc::parse::state {
class type_tuple_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for a tuple type: `[T, U, ...V[]]`, `[name: T]`, etc.
 */
class tuple_type_node final : public type_definition {
	friend class ::tscc::parse::state::type_tuple_state;

public:
	explicit tuple_type_node(lex::token open_bracket);

	type_definition::kind type_kind() const noexcept override {
		return kind::tuple;
	}

	/**
	 * \brief Get the tuple elements in order
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const tuple_element_node>>&
	elements() const noexcept;

private:
	lex::token open_bracket_;
	std::vector<std::unique_ptr<const tuple_element_node>> elements_;
	lex::token close_bracket_;
};

}  // namespace tscc::parse::ast
