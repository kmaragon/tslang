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
#include "../function_node.hpp"
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for function expressions (`const f = function () {}`)
 *
 * Wraps the shared function shape; the name is optional here.
 */
class function_expression_node final : public expression_node {
public:
	explicit function_expression_node(
		std::unique_ptr<const function_node> function);

	expression_node::kind expression_kind() const noexcept override {
		return kind::function_expr;
	}

	/**
	 * \brief Get the wrapped function
	 */
	[[nodiscard]] const function_node& function() const noexcept {
		return *function_;
	}

private:
	std::unique_ptr<const function_node> function_;
};

}  // namespace tscc::parse::ast
