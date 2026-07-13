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
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/expression/expression_node.hpp"
#include "../../ast/type/type_definition.hpp"
#include "../multiline_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a left-hand-side expression: a primary plus its chain
 *
 * The chain folds `.name`, `?.name`, `[index]`, `?.[index]`, `(args)`,
 * `?.(args)`, same-line `!` (non-null), and template literals (tagged
 * templates) onto the base. Unlike the type ladder, `[` and `(` bind
 * across line breaks — ASI only applies at the statement level.
 *
 * `new` recurses with for_new set: the inner chain stops before `(`
 * so the argument list binds to the `new`, after which the outer
 * chain continues (`new C().x`).
 *
 * `new.target` resolves here (a `.` right after `new`); `import.meta`
 * and `import(...)` are primaries (import_expression_state).
 *
 * A `<` after the base speculatively parses call type arguments
 * (`f<T>(x)`, `new Map<K, V>()`, `tag<T>\`s\``, and bare `f<T>`
 * instantiation expressions); when the follow token disproves the
 * reading, the parser replays the tokens and the `<` re-reads as a
 * comparison. Committed type arguments fold the base into an
 * instantiation_expression_node, so the chain continues on it.
 */
class lhs_expression_state : public multiline_state {
public:
	explicit lhs_expression_state(ast::expression_context ctx = {},
								  bool for_new = false);

	/**
	 * \brief Start with an already-built base (chain continues on it)
	 */
	lhs_expression_state(std::unique_ptr<const ast::expression_node> seed,
						 ast::expression_context ctx);

	state_result process_content(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;
	std::optional<state_result> on_eof() override;

private:
	ast::expression_context ctx_;
	std::unique_ptr<const ast::expression_node> base_;
	lex::token new_;
	lex::token accessor_;
	lex::token question_dot_;
	lex::token open_bracket_;
	lex::token open_paren_;
	lex::token close_paren_;
	std::vector<std::unique_ptr<const ast::expression_node>> args_;
	bool for_new_ = false;
	bool init_done_ = false;
	bool pending_name_ = false;
	bool pending_index_close_ = false;
	bool args_pending_ = false;
	bool tagged_pending_ = false;
	bool new_callee_pending_ = false;
	bool new_pending_ = false;
	bool expecting_meta_name_ = false;
	lex::token meta_dot_;
	lex::token type_args_less_;
	std::vector<std::unique_ptr<const ast::type_definition>> type_args_;
	lex::token type_args_greater_;
	bool type_args_pending_ = false;
	bool type_args_done_ = false;
	std::unique_ptr<const ast::expression_node> index_;
};

/**
 * \brief Parses a call argument list after the `(`
 *
 * Elements are assignment expressions; `...` spreads are wrapped as
 * spread elements. An empty slot (`f(,)`) is TS1109. Writes into the
 * owner's vector and completes with nullptr on `)`.
 */
class arguments_state : public parser_state {
public:
	arguments_state(std::vector<std::unique_ptr<const ast::expression_node>>*
						into,
					lex::token* close_paren, ast::expression_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::vector<std::unique_ptr<const ast::expression_node>>* into_;
	lex::token* close_paren_;
	ast::expression_context ctx_;
	lex::token ellipsis_;
	bool arg_filled_ = false;
};

}  // namespace tscc::parse::state
