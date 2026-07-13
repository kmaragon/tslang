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
#include <vector>
#include <tsclex/token.hpp>
#include "../../ast/expression/arrow_function_expression_node.hpp"
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/expression/expression_node.hpp"
#include "../../ast/parameter_node.hpp"
#include "../../ast/type/type_parameter_node.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Cover state for `( ... )`: parenthesized expression or arrow head
 *
 * Implements the ECMAScript cover grammar structurally: items are
 * parsed in a form valid for both readings until a committing token
 * appears. Identifier items stay dual; `:`/`?`/`...` commit to
 * parameters; operators commit to expressions; `(a = b)` stays dual
 * (assignment expression, re-read as a defaulted parameter if `=>`
 * follows). After `)`, `=>` (optionally preceded by a return type
 * annotation) selects the arrow reading; anything else folds the items
 * into a parenthesized (comma) expression.
 *
 * `identifier ?` needs one more token: `:` `,` `)` mean an optional
 * parameter, anything else a ternary condition.
 *
 * Destructuring parameters ride the same cover: `{`/`[` items parse
 * as literals and re-read into binding patterns when `=>` (or a `:`
 * annotation directly after the item) commits the arrow.
 */
class paren_or_arrow_state : public multiline_state {
public:
	paren_or_arrow_state(lex::token open_paren, ast::expression_context ctx);

	/**
	 * \brief Start with a preceding `async` head
	 *
	 * The arrow reading marks the arrow async; the expression reading
	 * becomes a *call* of a function named `async` (`async(x)`), so
	 * `...` items stay dual as spread-vs-rest.
	 */
	paren_or_arrow_state(lex::token open_paren, ast::expression_context ctx,
						 lex::token async_keyword);

	/**
	 * \brief Start with pre-parsed generic-arrow type parameters
	 *
	 * Used by angle_expression_state once `<T>(` commits the arrow
	 * speculation; the expression reading is then impossible, so a
	 * non-arrow resolution surfaces as the speculation's rollback.
	 */
	paren_or_arrow_state(
		lex::token open_paren, ast::expression_context ctx,
		lex::token less_than,
		std::vector<std::unique_ptr<const ast::type_parameter_node>>
			type_parameters,
		lex::token greater_than);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	/// One `(`-list item: exactly one of the fields is engaged
	struct item {
		std::unique_ptr<const ast::parameter_node> param;
		std::unique_ptr<const ast::expression_node> expr;
		lex::token ident;
		lex::token spread_ellipsis;
	};

	state_result finish_as_expression(const lex::token& token);
	state_result begin_arrow(parser& p, const lex::token& arrow);

	ast::expression_context ctx_;
	lex::token async_;
	lex::token type_params_less_;
	std::vector<std::unique_ptr<const ast::type_parameter_node>>
		type_parameters_;
	lex::token type_params_greater_;
	lex::token open_paren_;
	lex::token close_paren_;
	std::vector<item> items_;
	std::vector<lex::token> commas_;
	lex::token captured_ident_;
	lex::token pending_question_;
	lex::token pending_spread_;
	std::unique_ptr<ast::arrow_function_expression_node> arrow_;
	bool committed_arrow_ = false;
	bool speculating_return_type_ = false;
	bool trailing_comma_ = false;
	bool item_done_ = false;
	bool after_close_ = false;
	bool return_type_pushed_ = false;
	bool return_type_done_ = false;
	bool body_pushed_ = false;
};

/**
 * \brief Parses an arrow function body
 *
 * An expression body parses at assignment level. Block bodies await
 * the statement grammar.
 */
class arrow_body_state : public parser_state {
public:
	explicit arrow_body_state(ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::expression_context ctx_;
};

}  // namespace tscc::parse::state
