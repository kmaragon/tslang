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
#include <tsclex/token.hpp>
#include "../../ast/type/mapped_type_node.hpp"
#include "../../ast/type/object_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Root state for `{ member [; , or newline] member* }` object type literals
 *
 * Pushed by type_primary_state on `{`. Absorbs member-list separators
 * (`;`, `,`, newline) directly at this level, pushes a
 * type_object_member_state for each member, and completes on `}`.
 *
 * When a member turns out to be a mapped type member (`[K in T]`), the
 * whole braced construct is a mapped type — the object node is
 * discarded in favour of the mapped node, and any other member is
 * TS7061. Microsoft parses the extra members and reports from the
 * checker; the illegality is fully syntactic, so TSCC throws at parse
 * time, at the first offending member.
 */
class type_object_state : public parser_state {
public:
	/**
	 * \brief Start after the `{`
	 *
	 * \param allow_mapped whether a `[K in T]` member commits the whole
	 *        construct as a mapped type. True for type literals; false
	 *        for interface bodies, which never take the mapped path
	 *        (Microsoft reads the name as an `in`-expression → TS1169).
	 */
	type_object_state(lex::token open_brace, ast::type_context ctx,
					  bool allow_mapped = true);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	/**
	 * \brief Propagated type context
	 */
	[[nodiscard]] const ast::type_context& ctx() const noexcept { return ctx_; }

private:
	std::unique_ptr<ast::object_type_node> node_;
	std::unique_ptr<ast::mapped_type_node> mapped_;
	std::optional<lex::source_location> first_member_loc_;
	ast::type_context ctx_;
	bool allow_mapped_;
	bool mapped_separator_ok_ = false;
};

/**
 * \brief Dispatches an object type member based on its first tokens
 *
 * Dispatch:
 *   `[` → index signature, entity-name computed name (`[Symbol.iterator]`),
 *         literal computed name (`["key"]`, `[0]`), or mapped type
 *         member (`[K in T]`); general expression computed names
 *         (`[expr]`) await the expression grammar
 *   `+` / `-` → mapped type readonly sign (commits once `readonly` follows)
 *   `(`, `<` → call signature
 *   `new` / `get` / `set` → construct/accessor (or property so named)
 *   name-like (identifiers, literals, any keyword) → property/method
 *
 * Modifier keywords (`readonly`, `public`, `static`, ...) are captured
 * and resolved against the following token: a member continuation
 * (`:`, `?`, `(`, `<`, separators) means the keyword was the property
 * name; anything else makes it a modifier — `readonly` is kept, the
 * class-only ones are TS1070, and duplicates are TS1030.
 */
class type_object_member_state : public parser_state {
public:
	explicit type_object_member_state(ast::type_context ctx,
									  bool allow_mapped = true);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	lex::token readonly_;
	lex::token pending_modifier_;
	lex::token mapped_sign_;
	bool allow_mapped_;

	class visitor;
};

}  // namespace tscc::parse::state
