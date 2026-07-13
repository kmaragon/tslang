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
#include "../../ast/type/mapped_type_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Coordinator for mapped type parsing
 *
 * A mapped type `{ [+|-]?readonly? [K in T as U] [+|-]?? (: V)? }`
 * commits in one of two ways, mirroring Microsoft's lookahead:
 * a `+`/`-` sign at member start commits as soon as `readonly`
 * follows (the head `[ K in` is then *required*), while the bare
 * `[K` form only commits once `in` is seen after the key name.
 *
 * The coordinator completes with the mapped_type_node when the chain
 * returns; the enclosing type_object_state swaps its object node for
 * the mapped node and enforces member exclusivity (TS7061).
 */
class type_mapped_state : public parser_state {
public:
	/**
	 * \brief Committed via `+`/`-` + `readonly`; head not yet consumed
	 */
	type_mapped_state(lex::token readonly_sign, lex::token readonly_token,
					  ast::type_context ctx);

	/**
	 * \brief Committed via `[ name in`; the chain resumes at the constraint
	 */
	type_mapped_state(lex::token readonly_token, lex::token open_bracket,
					  lex::token key_name, lex::token in_token,
					  ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	[[nodiscard]] const ast::type_context& ctx() const noexcept { return ctx_; }

private:
	friend class mapped_open_bracket_state;
	friend class mapped_key_state;
	friend class mapped_in_state;
	friend class mapped_constraint_state;
	friend class mapped_name_type_state;
	friend class mapped_suffix_state;
	friend class mapped_value_state;

	std::unique_ptr<ast::mapped_type_node> node_;
	ast::type_context ctx_;
	bool head_done_ = false;
	bool started_ = false;
};

/**
 * \brief Consumes the `[` of a sign-committed mapped type (TS1005 else)
 */
class mapped_open_bracket_state : public parser_state {
public:
	explicit mapped_open_bracket_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
};

/**
 * \brief Consumes the mapped type parameter name (TS1003 else)
 */
class mapped_key_state : public parser_state {
public:
	explicit mapped_key_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
};

/**
 * \brief Consumes `in` (TS1005 else), pushes the constraint
 */
class mapped_in_state : public parser_state {
public:
	explicit mapped_in_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
};

/**
 * \brief Wraps the constraint type parse, then dispatches `as` or `]`
 */
class mapped_constraint_state : public parser_state {
public:
	explicit mapped_constraint_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
	bool type_done_ = false;
};

/**
 * \brief Wraps the `as` name clause type parse, then consumes `]`
 */
class mapped_name_type_state : public parser_state {
public:
	explicit mapped_name_type_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
	bool type_done_ = false;
};

/**
 * \brief Parses the optional `[+|-]?` question modifier and `:` value
 *
 * Completes (with reprocess) on the first token that ends the mapped
 * member — the value type is optional (`{ [K in T] }`).
 */
class mapped_suffix_state : public parser_state {
public:
	explicit mapped_suffix_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
};

/**
 * \brief Wraps the value type parse
 */
class mapped_value_state : public parser_state {
public:
	explicit mapped_value_state(type_mapped_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_mapped_state* coord_;
};

}  // namespace tscc::parse::state
