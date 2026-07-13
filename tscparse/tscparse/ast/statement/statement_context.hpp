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
 * \brief Context flags propagated through statement parsing
 *
 * The jump statements are legal only inside particular enclosing
 * constructs — properties of the statement nesting, not the scope
 * (`for (;;) break;` is fine at module top level). Loop and switch
 * states set the flags on their body contexts; function bodies will
 * set allow_return.
 */
struct statement_context {
	/// Whether `return` is legal here (inside a function body, TS1108)
	bool allow_return = false;

	/// Whether `break` is legal here (iteration/switch bodies, TS1105)
	bool allow_break = false;

	/// Whether `continue` is legal here (iteration bodies, TS1104)
	bool allow_continue = false;

	/// Whether this is the lone body of an `if`/`else`/loop/label —
	/// lexical declarations are illegal there (TS1156). Blocks clear it.
	bool single_statement = false;

	/// Whether the declaration is ambient (`declare` or an ambient
	/// module/namespace body) — initializers are then TS1039.
	bool ambient = false;

	/// Context for an iteration statement body
	[[nodiscard]] statement_context loop_body() const noexcept {
		auto inner = *this;
		inner.allow_break = true;
		inner.allow_continue = true;
		return inner;
	}

	/// Context for switch case-clause statements
	[[nodiscard]] statement_context switch_body() const noexcept {
		auto inner = *this;
		inner.allow_break = true;
		return inner;
	}
};

}  // namespace tscc::parse::ast
