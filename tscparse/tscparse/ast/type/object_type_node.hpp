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
#include "type_definition.hpp"
#include "type_member_node.hpp"

namespace tscc::parse::state {
class type_object_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for an object type literal: `{ a: string; [k: K]: V }`
 */
class object_type_node final : public type_definition {
	friend class ::tscc::parse::state::type_object_state;

public:
	explicit object_type_node(lex::token open_brace);

	type_definition::kind type_kind() const noexcept override {
		return kind::object;
	}

	/**
	 * \brief Get the member list
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const type_member_node>>&
	members() const noexcept;

private:
	lex::token open_brace_;
	std::vector<std::unique_ptr<const type_member_node>> members_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
