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
#include "../../ast/type/tuple_element_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Coordinator for a single tuple element
 *
 * Pushes `tuple_element_rest_state` to handle optional leading `...`,
 * then the dispatch chain figures out label-vs-bare-type disambiguation.
 * Holds an ambiguous `captured_identifier_` token that the chain writes
 * when it consumes an identifier at the first type-start position
 * before the label-vs-type decision is made.
 */
class tuple_element_state : public parser_state {
public:
	explicit tuple_element_state(ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	[[nodiscard]] const ast::type_context& ctx() const noexcept { return ctx_; }

private:
	friend class tuple_element_rest_state;
	friend class tuple_element_dispatch_state;
	friend class tuple_element_after_identifier_state;
	friend class tuple_element_after_question_state;

	std::unique_ptr<ast::tuple_element_node> node_;
	ast::type_context ctx_;
	lex::token captured_identifier_;
	bool started_ = false;
};

/**
 * \brief Consumes the optional `...` rest marker then delegates to dispatch
 */
class tuple_element_rest_state : public parser_state {
public:
	explicit tuple_element_rest_state(tuple_element_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	tuple_element_state* coord_;
};

/**
 * \brief Dispatches the first non-rest token of a tuple element
 *
 * If it's an identifier-like token, captures it as a potential label
 * and pushes `tuple_element_after_identifier_state` to disambiguate.
 * Otherwise pushes `type_expression_state` directly for a bare type
 * element.
 */
class tuple_element_dispatch_state : public parser_state {
public:
	explicit tuple_element_dispatch_state(tuple_element_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	tuple_element_state* coord_;

	class visitor;
};

/**
 * \brief Dispatches the token after a captured-identifier lookahead
 *
 *   `:` → label path.
 *   `?` → potential labeled-optional; defer via after-question state.
 *   anything else → identifier was a bare type reference; continue there.
 */
class tuple_element_after_identifier_state : public parser_state {
public:
	explicit tuple_element_after_identifier_state(tuple_element_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	tuple_element_state* coord_;

	class visitor;
};

/**
 * \brief Parses a captured-identifier type reference and any array postfix
 *
 * Used by the fall-through paths of `tuple_element_after_identifier_state`
 * where the captured identifier is the start of a bare type. Pushes a
 * pre-seeded `type_reference_state` to consume the rest of the qualified
 * name and any generics, then wraps the result in `type_postfix_state`
 * when the next token is `[` so that array suffixes like `T[]` and
 * `T<U>[]` are absorbed before the element completes.
 */
class tuple_element_ref_tail_state : public parser_state {
public:
	tuple_element_ref_tail_state(lex::token first_segment,
								 ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	lex::token first_segment_;
	std::unique_ptr<const ast::type_definition> base_;
	bool ref_pushed_ = false;
	bool ref_done_ = false;
};

/**
 * \brief Dispatches the token after a captured-identifier + `?` lookahead
 *
 *   `:` → labeled-optional path.
 *   anything else → post-type `?` on the bare identifier type reference.
 */
class tuple_element_after_question_state : public parser_state {
public:
	explicit tuple_element_after_question_state(tuple_element_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	tuple_element_state* coord_;

	class visitor;
};

}  // namespace tscc::parse::state
