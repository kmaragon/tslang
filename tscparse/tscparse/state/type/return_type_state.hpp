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
#include "../../ast/type/type_predicate_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a return type or type predicate
 *
 * Used in return-type positions (after `=>` in function types and
 * after `:` in call/construct/method signatures), where Microsoft's
 * grammar admits type predicates in addition to plain types:
 *
 *   `x is T` / `this is T`       → predicate
 *   `asserts x` / `asserts x is T` → assertion predicate
 *   anything else                → plain type expression
 *
 * `asserts` and the predicate parameter double as type names, so the
 * decision is deferred one token (`is` after a captured identifier
 * commits to a predicate; otherwise the identifier seeds the ladder).
 */
class return_type_state : public multiline_state {
public:
	explicit return_type_state(ast::type_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	std::unique_ptr<ast::type_predicate_node> predicate_;
	lex::token captured_;
	bool committed_ = false;
};

}  // namespace tscc::parse::state
