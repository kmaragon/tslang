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
#include "../class_node.hpp"
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for class expressions (`const C = class { }`)
 *
 * Wraps the shared class shape; the name is optional here.
 */
class class_expression_node final : public expression_node {
public:
	explicit class_expression_node(std::unique_ptr<const class_node> node);

	expression_node::kind expression_kind() const noexcept override {
		return kind::class_expr;
	}

	/**
	 * \brief Get the wrapped class
	 */
	[[nodiscard]] const class_node& declaration() const noexcept {
		return *class_;
	}

private:
	std::unique_ptr<const class_node> class_;
};

}  // namespace tscc::parse::ast
