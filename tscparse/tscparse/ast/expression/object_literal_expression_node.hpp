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
#include <optional>
#include <vector>
#include <tsclex/token.hpp>
#include "../class_member_nodes.hpp"
#include "../property_name.hpp"
#include "expression_node.hpp"

namespace tscc::parse::state {
class object_literal_state;
class object_literal_member_state;
namespace detail {
struct binding_pattern_reread;
}
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief One member of an object literal
 *
 * The forms are distinguished by which fields are set:
 * - property: name + colon + value (`a: 1`)
 * - shorthand: name only (`a`)
 * - shorthand with cover initializer: name + eq + initializer
 *   (`{ a = 1 }` — only meaningful as a destructuring target)
 * - spread: ellipsis + value (`...rest`)
 * - method / accessor: the member slot (`f() { }`, `get x() { }`),
 *   sharing the class member node shapes as Microsoft does
 */
struct object_literal_member {
	/// The `...` token for spread members
	lex::token ellipsis;
	/// The member name for property/shorthand members
	std::optional<property_name> name;
	/// The `:` token for property members
	lex::token colon;
	/// The value for property/spread members
	std::unique_ptr<const expression_node> value;
	/// The `=` of a shorthand cover initializer
	lex::token eq;
	/// The cover initializer, or null
	std::unique_ptr<const expression_node> initializer;
	/// The method or accessor, or null for the other forms
	std::unique_ptr<const class_member_node> member;
};

/**
 * \brief AST node for object literals (`{ a: 1, b, ...rest }`)
 */
class object_literal_expression_node final : public expression_node {
public:
	explicit object_literal_expression_node(lex::token open_brace);

	expression_node::kind expression_kind() const noexcept override {
		return kind::object_literal;
	}

	/**
	 * \brief Get the members in source order
	 */
	[[nodiscard]] const std::vector<object_literal_member>& members()
		const noexcept {
		return members_;
	}

private:
	friend class state::object_literal_state;
	friend class state::object_literal_member_state;
	/// Re-reads the cover literal as a binding pattern at `=>` commit.
	friend struct state::detail::binding_pattern_reread;

	lex::token open_brace_;
	std::vector<object_literal_member> members_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
