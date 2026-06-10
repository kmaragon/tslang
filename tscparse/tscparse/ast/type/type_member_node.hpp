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

#include <cstdint>
#include "../ast_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief Abstract base for members of an object type literal
 *
 * Covers property signatures, index signatures, and (future) call,
 * construct, method, and accessor signatures.
 */
class type_member_node : public ast_node {
public:
	/**
	 * \brief Discriminant for object type literal member dispatch
	 */
	enum class member_kind : uint8_t {
		property_signature,
		index_signature,
		// TODO: call_signature
		// TODO: construct_signature
		// TODO: method_signature
		// TODO: accessor_signature
	};

	~type_member_node() override = default;

	ast_node::kind node_kind() const noexcept final {
		return ast_node::kind::type_member;
	}

	/**
	 * \brief Get the member kind
	 */
	[[nodiscard]] virtual member_kind type_member_kind() const noexcept = 0;

protected:
	type_member_node() = default;
};

}  // namespace tscc::parse::ast
