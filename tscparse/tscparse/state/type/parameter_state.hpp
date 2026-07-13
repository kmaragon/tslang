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
#include "../../ast/parameter_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a single signature parameter
 *
 * Handles `name`, `name?`, `name: T`, `...rest: T[]`, and `this: T`.
 * Completes with reprocess on the `,` or `)` that ends the parameter
 * so the owning list state handles separators.
 *
 * With allow_initializer set (value parameters — arrow functions,
 * function/method implementations), `= expr` parses as a default
 * value; in signature contexts the `=` is TS2371, and combining `?`
 * with a default is TS1015 — both reported at the parameter start.
 */
class parameter_state : public parser_state {
public:
	explicit parameter_state(ast::type_context ctx,
							 bool allow_initializer = false);

	/**
	 * \brief Start with an already-consumed parameter name
	 *
	 * Used by type_paren_or_function_state when an identifier was
	 * captured before paren-vs-function-type disambiguation resolved
	 * to a function type.
	 */
	parameter_state(lex::token name, ast::type_context ctx,
					bool allow_initializer = false);

	/**
	 * \brief Start with the name and `?` already consumed
	 *
	 * Used by paren_or_arrow_state once an `identifier ?` capture
	 * resolves to an optional parameter rather than a ternary.
	 */
	parameter_state(lex::token name, lex::token question,
					ast::type_context ctx, bool allow_initializer);

	/**
	 * \brief Start with an already-parsed destructuring pattern
	 *
	 * Used by paren_or_arrow_state when a `:` after a literal item
	 * commits the cover grammar to arrow parameters (`({a}: T) =>`).
	 */
	parameter_state(std::unique_ptr<const ast::binding_pattern> pattern,
					ast::type_context ctx, bool allow_initializer);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	/// Where the parameter begins — TS1015/TS2371 report here.
	[[nodiscard]] const lex::source_location& start_location() const;

	ast::type_context ctx_;
	std::unique_ptr<ast::parameter_node> node_;
	bool name_done_ = false;
	bool allow_initializer_ = false;
	lex::token pending_at_;
	std::optional<lex::source_location> pattern_default_location_;
	bool decorator_expression_pushed_ = false;
	bool pattern_pushed_ = false;
	bool initializer_pushed_ = false;
};

}  // namespace tscc::parse::state
