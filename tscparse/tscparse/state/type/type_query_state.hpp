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
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_query_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses typeof queries: `typeof x`, `typeof A.B.C`, `typeof X<T>`
 *
 * Entered after the `typeof` keyword has been consumed. Parses the
 * dot-separated entity name and optional type arguments (TS 4.7
 * instantiation expression syntax in type position). When the entity
 * is an `import(...)` form, delegates to import_type_state and the
 * typeof keyword transfers onto the resulting import_type_node.
 */
class type_query_state : public multiline_state {
public:
	type_query_state(const lex::token& typeof_keyword, ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	std::optional<state_result> on_eof() override;

private:
	ast::type_context ctx_;
	std::unique_ptr<ast::type_query_node> node_;
	bool expect_segment_ = true;
	bool type_args_done_ = false;
	bool import_path_ = false;
};

}  // namespace tscc::parse::state
