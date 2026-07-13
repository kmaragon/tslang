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

namespace tscc::parse::ast {

/**
 * \brief Context flags propagated through the expression precedence ladder
 */
struct expression_context {
	/// Whether `in` may appear as a relational operator; cleared for the
	/// init clause of a classic `for` statement, restored inside any
	/// bracketed construct
	bool allows_in = true;

	/// Set while parsing the true branch of a conditional expression.
	/// Disambiguates `c ? (x) : y` (ternary colon) from
	/// `c ? (x): T => e` (arrow return type): the arrow reading is
	/// try-parsed first, exactly as Microsoft does, and rolls back to
	/// the ternary colon when no `=>` follows the return type.
	bool in_conditional_true_branch = false;

	/// Context for a nested expression position (bracketed index,
	/// argument, array element): the positional restrictions do not
	/// carry into it.
	[[nodiscard]] expression_context nested() const noexcept {
		return expression_context{};
	}
};

}  // namespace tscc::parse::ast
