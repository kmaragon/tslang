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
#include "../../ast/type/index_signature_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Coordinator for index signature parsing
 *
 * Pushed by type_object_member_state. Pushes the full index head+tail
 * chain (`[ name : keyType ] : valueType`) on first process; completes
 * with the built index_signature_node when the chain returns.
 */
class type_index_signature_state : public parser_state {
public:
	type_index_signature_state(lex::token readonly_token,
							   ast::type_context ctx);

	/**
	 * \brief Start with `[` and the key name already consumed
	 *
	 * Used by the member bracket dispatch once the token after the key
	 * name (`:`) confirmed an index signature rather than a computed
	 * property name. The chain resumes at the key-colon position.
	 */
	type_index_signature_state(lex::token readonly_token,
							   lex::token open_bracket, lex::token key_name,
							   ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	[[nodiscard]] const ast::type_context& ctx() const noexcept { return ctx_; }

private:
	friend class index_signature_open_bracket_state;
	friend class index_signature_key_name_state;
	friend class index_signature_key_colon_state;
	friend class index_signature_key_type_state;
	friend class index_signature_value_colon_state;
	friend class index_signature_value_type_state;

	std::unique_ptr<ast::index_signature_node> node_;
	ast::type_context ctx_;
	bool started_ = false;
};

/**
 * \brief Consumes `[`, pushes key_name
 */
class index_signature_open_bracket_state : public parser_state {
public:
	explicit index_signature_open_bracket_state(
		type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;

	class visitor;
};

/**
 * \brief Consumes the key identifier, pushes key_colon
 */
class index_signature_key_name_state : public parser_state {
public:
	explicit index_signature_key_name_state(type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;

	class visitor;
};

/**
 * \brief Consumes `:`, pushes key_type (which wraps type_expression + `]`)
 */
class index_signature_key_colon_state : public parser_state {
public:
	explicit index_signature_key_colon_state(type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;

	class visitor;
};

/**
 * \brief Wraps the key type parse and then consumes `]`
 *
 * Pushes type_expression_state on first process, stores the returned
 * type on the coord via accept_child, then expects `]` on the next
 * process call. Pushes value_colon when `]` is consumed.
 */
class index_signature_key_type_state : public parser_state {
public:
	explicit index_signature_key_type_state(type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;
	bool type_done_ = false;
};

/**
 * \brief Consumes the `:` between `]` and the value type, pushes value_type
 */
class index_signature_value_colon_state : public parser_state {
public:
	explicit index_signature_value_colon_state(
		type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;

	class visitor;
};

/**
 * \brief Wraps the value type parse
 *
 * Pushes type_expression_state on first process, stores the returned
 * type on the coord, and completes.
 */
class index_signature_value_type_state : public parser_state {
public:
	explicit index_signature_value_type_state(
		type_index_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_index_signature_state* coord_;
};

}  // namespace tscc::parse::state
