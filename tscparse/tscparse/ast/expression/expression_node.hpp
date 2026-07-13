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
 * \brief Abstract base class for all expression nodes
 *
 * Provides compile-time safety for expression positions: any AST slot
 * that expects an expression uses unique_ptr<const expression_node>
 * rather than bare ast_node, catching misuse at compile time.
 */
class expression_node : public ast_node {
public:
	/**
	 * \brief Discriminant for expression dispatch
	 */
	enum class kind : uint8_t {
		identifier,
		literal,
		template_literal,
		regex,
		this_expr,
		super_expr,
		array_literal,
		object_literal,
		paren,
		member_access,
		element_access,
		call,
		new_expr,
		tagged_template,
		non_null,
		unary,
		update,
		binary,
		conditional,
		assignment,
		arrow_function,
		function_expr,
		class_expr,
		yield_expr,
		meta_property,
		import_call,
		instantiation,
		spread,
		type_assertion,
		// Elements and fragments share the kind; see
		// jsx_element_expression_node::is_fragment().
		jsx_element,
	};

	~expression_node() override = default;

	ast_node::kind node_kind() const noexcept final {
		return ast_node::kind::expression;
	}

	/**
	 * \brief Get the expression kind
	 */
	[[nodiscard]] virtual expression_node::kind expression_kind()
		const noexcept = 0;

protected:
	expression_node() = default;
};

}  // namespace tscc::parse::ast
