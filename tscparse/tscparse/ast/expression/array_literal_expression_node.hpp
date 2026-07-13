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
#include "expression_node.hpp"

namespace tscc::parse::state {
class array_literal_state;
namespace detail {
struct binding_pattern_reread;
}
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for array literals (`[1, , ...rest]`)
 *
 * Elisions are null element entries; spread elements appear as
 * spread_element_expression_node values.
 */
class array_literal_expression_node final : public expression_node {
public:
	explicit array_literal_expression_node(lex::token open_bracket);

	expression_node::kind expression_kind() const noexcept override {
		return kind::array_literal;
	}

	/**
	 * \brief Get the elements; a null entry is an elision
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const expression_node>>&
	elements() const noexcept {
		return elements_;
	}

private:
	friend class state::array_literal_state;
	/// Re-reads the cover literal as a binding pattern at `=>` commit.
	friend struct state::detail::binding_pattern_reread;

	lex::token open_bracket_;
	std::vector<std::unique_ptr<const expression_node>> elements_;
	lex::token close_bracket_;
};

}  // namespace tscc::parse::ast
