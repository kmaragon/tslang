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
#include "type_definition.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for indexed access type expressions (`T[K]`)
 */
class indexed_access_type_node final : public type_definition {
public:
	indexed_access_type_node(std::unique_ptr<const type_definition> object,
							 lex::token open_bracket,
							 std::unique_ptr<const type_definition> index,
							 lex::token close_bracket);

	type_definition::kind type_kind() const noexcept override {
		return kind::indexed_access;
	}

	/**
	 * \brief Get the object type being indexed
	 */
	[[nodiscard]] const type_definition& object_type() const noexcept;

	/**
	 * \brief Get the index type
	 */
	[[nodiscard]] const type_definition& index_type() const noexcept;

private:
	std::unique_ptr<const type_definition> object_;
	lex::token open_bracket_;
	std::unique_ptr<const type_definition> index_;
	lex::token close_bracket_;
};

}  // namespace tscc::parse::ast
