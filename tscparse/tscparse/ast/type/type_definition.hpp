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

namespace tscc::parse::state {
class type_paren_or_function_state;
}

namespace tscc::parse::ast {

/**
 * \brief Abstract base class for all type expression nodes
 *
 * Provides compile-time safety for type positions: any AST slot that
 * expects a type expression uses unique_ptr<const type_definition>
 * rather than bare ast_node, catching misuse at compile time.
 */
class type_definition : public ast_node {
public:
	/**
	 * \brief Discriminant for type expression dispatch
	 */
	enum class kind : uint8_t {
		keyword,
		literal,
		template_literal,
		this_kind,
		reference,
		array,
		indexed_access,
		union_kind,
		intersection,
		object,
		mapped,
		tuple,
		query,
		import_type,
		type_operator,
		conditional,
		infer,
		function_type,
		constructor_type,
		predicate,
	};

	~type_definition() override = default;

	ast_node::kind node_kind() const noexcept final {
		return ast_node::kind::type_definition;
	}

	/**
	 * \brief Get the type expression kind
	 */
	[[nodiscard]] virtual type_definition::kind type_kind() const noexcept = 0;

	/**
	 * \brief Whether this type was written inside parentheses
	 *
	 * Parenthesized types have no dedicated node; the wrapper is recorded
	 * here instead. Grammar rules that distinguish literal forms from
	 * parenthesized ones (e.g. `readonly` requiring an array or tuple
	 * *literal* type, TS1354) consult this flag.
	 */
	[[nodiscard]] bool parenthesized() const noexcept { return parenthesized_; }

protected:
	type_definition() = default;

private:
	friend class state::type_paren_or_function_state;

	bool parenthesized_ = false;
};

}  // namespace tscc::parse::ast
