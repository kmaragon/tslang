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
 * \brief Context flags propagated through the type expression precedence ladder
 *
 * Different type expression positions have different restrictions.
 * These flags allow parse-time enforcement of constructs that are
 * syntactically valid only in specific contexts.
 */
struct type_context {
	/// Whether `unique symbol` is allowed (only in const variable declarations
	/// and readonly static/interface properties)
	bool allows_unique_symbol = false;

	/// Whether `const` type parameters are allowed (only in call/new expressions)
	bool allows_const_type_params = false;

	/// Whether conditional types (`A extends B ? C : D`) may begin at this
	/// level; cleared while parsing the extends clause of an enclosing
	/// conditional (Microsoft's noConditionalTypes), restored inside
	/// parentheses
	bool allows_conditional_types = true;

	/// Whether `infer T` declarations are allowed (only within the extends
	/// clause of a conditional type)
	bool allows_infer = false;

	/// Whether function/constructor type notation may begin here; cleared
	/// for type operator operands (`keyof () => T` is illegal), restored
	/// whenever a fresh type expression column starts
	bool allows_function_types = true;

	/// Set when parsing a union constituent that follows a `|`; function
	/// and constructor type notation must be parenthesized there
	/// (TS1385/TS1387)
	bool in_union_member = false;

	/// Set when parsing an intersection constituent that follows a `&`;
	/// function and constructor type notation must be parenthesized there
	/// (TS1386/TS1388)
	bool in_intersection_member = false;

	/// Context for a nested type position: an annotation, argument,
	/// member, element, or bracketed inner type. The column-level
	/// restrictions do not carry into it — conditional types become
	/// legal again (Microsoft resets its disallow flag on every nested
	/// parseType, so `T extends () => T extends U ? 1 : 0 ? A : B`
	/// binds the conditional inside the return type), as does function
	/// type notation. `allows_infer` deliberately propagates.
	[[nodiscard]] type_context nested() const noexcept {
		auto inner = *this;
		inner.allows_conditional_types = true;
		inner.allows_function_types = true;
		return inner;
	}
};

}  // namespace tscc::parse::ast
