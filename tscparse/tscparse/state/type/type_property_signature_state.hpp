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
#include "../../ast/type/property_signature_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Coordinator for property signature parsing
 *
 * Pushed by type_object_member_state. Pushes the property head chain
 * (name → question → colon → type_expression) on first process; completes
 * with the built property_signature_node when the chain returns.
 */
class type_property_signature_state : public parser_state {
public:
	type_property_signature_state(lex::token readonly_token,
								   ast::type_context ctx);

	/**
	 * \brief Start with an already-consumed property name
	 *
	 * Used when a keyword that doubles as a member-position keyword
	 * (`new`, `get`, `set`, `readonly`) turned out to be the property
	 * name itself; the chain resumes at the question-mark position.
	 */
	type_property_signature_state(lex::token name, lex::token readonly_token,
								  ast::type_context ctx);

	/**
	 * \brief Start with an already-consumed computed property name
	 *
	 * For entity names (`[A.B]`) the qualified name carries the
	 * segments; for literal names (`["s"]`, `[0]`) the literal token is
	 * passed as \p literal_name and the qualified name is empty. The
	 * chain resumes at the question-mark position.
	 */
	type_property_signature_state(lex::token open_bracket,
								  ast::qualified_name computed_name,
								  lex::token literal_name,
								  lex::token close_bracket,
								  lex::token readonly_token,
								  ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

	[[nodiscard]] const ast::type_context& ctx() const noexcept { return ctx_; }

private:
	friend class property_signature_name_state;
	friend class property_signature_question_state;
	friend class property_signature_colon_state;

	std::unique_ptr<ast::property_signature_node> node_;
	ast::type_context ctx_;
	bool started_ = false;
};

/**
 * \brief Consumes the property name and pushes the question-mark state
 */
class property_signature_name_state : public parser_state {
public:
	explicit property_signature_name_state(
		type_property_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_property_signature_state* coord_;

	class visitor;
};

/**
 * \brief Consumes an optional `?`, then pushes the colon state
 */
class property_signature_question_state : public parser_state {
public:
	explicit property_signature_question_state(
		type_property_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_property_signature_state* coord_;

	class visitor;
};

/**
 * \brief Consumes `:`, then pushes type_expression_state for the property type
 */
class property_signature_colon_state : public parser_state {
public:
	explicit property_signature_colon_state(
		type_property_signature_state* coord);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	type_property_signature_state* coord_;

	class visitor;
};

}  // namespace tscc::parse::state
