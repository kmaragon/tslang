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
#include "expression/expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief One decorator: `@` followed by its expression
 *
 * The expression is a left-hand-side expression per the Decorator
 * production (`@dec`, `@ns.dec`, `@dec(args)`, `@(anything)`).
 * Decorators appear on classes, class members, and parameters;
 * whether a particular placement is legal under the configured
 * decorator flavor is a later pass's concern.
 */
struct decorator {
	/// The `@` token
	lex::token at;
	/// The decorator expression
	std::unique_ptr<const expression_node> expression;
};

}  // namespace tscc::parse::ast
