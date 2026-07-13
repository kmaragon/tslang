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
#include "../../ast/type/import_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses import types: `import("mod")`, `import("mod").A.B<Args>`
 *
 * Entered after the `import` keyword has been consumed in a type
 * position. Also handles the `typeof import("mod")` form via the
 * typeof-seeded constructor (used by type_query_state). Consumes the
 * parenthesized module specifier, then the optional dotted qualifier
 * and optional type arguments.
 */
class import_type_state : public multiline_state {
public:
	import_type_state(const lex::token& import_keyword, ast::type_context ctx);

	/**
	 * \brief Start a `typeof import(...)` form
	 *
	 * Used by type_query_state when the token after `typeof` is the
	 * `import` keyword; the typeof keyword transfers onto the
	 * import_type_node (mirroring Microsoft's isTypeOf flag).
	 */
	import_type_state(const lex::token& typeof_keyword,
					  const lex::token& import_keyword, ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	std::optional<state_result> on_eof() override;

private:
	ast::type_context ctx_;
	std::unique_ptr<ast::import_type_node> node_;
	bool open_paren_seen_ = false;
	bool specifier_seen_ = false;
	bool close_paren_seen_ = false;
	bool expect_segment_ = false;
	bool type_args_done_ = false;
};

/**
 * \brief Parses the import attributes argument of an import type
 *
 * Entered after the comma in `import("mod", { with: { ... } })`.
 * Consumes the wrapper `{`, the `with`/`assert` keyword, the `:`, the
 * attributes object (shared with import statements via
 * import_attributes_state), and the wrapper `}`. Completes with nullptr
 * after populating the node directly; the parent still expects `)`.
 */
class import_type_attributes_state : public parser_state {
public:
	explicit import_type_attributes_state(ast::import_type_node* node);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::import_type_node* node_;
	bool open_brace_seen_ = false;
	bool keyword_seen_ = false;
	bool colon_pushed_ = false;
};

}  // namespace tscc::parse::state
