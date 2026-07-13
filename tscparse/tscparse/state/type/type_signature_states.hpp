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
#include "../../ast/expression/expression_node.hpp"
#include "../../ast/parameter_node.hpp"
#include "../../ast/qualified_name.hpp"
#include "../../ast/type/accessor_signature_node.hpp"
#include "../../ast/type/call_signature_node.hpp"
#include "../../ast/type/construct_signature_node.hpp"
#include "../../ast/type/method_signature_node.hpp"
#include "../../ast/type/property_signature_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../ast/type/type_parameter_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses the shared signature tail `<TP>? ( Params ) (: Type)?`
 *
 * Used by call, construct, and method signatures. Writes results
 * through the owner's member pointers and completes with nullptr.
 * The return annotation is optional; the context is passed through
 * unchanged so `infer` remains legal inside members of an extends
 * clause object type.
 */
class signature_tail_state : public parser_state {
public:
	signature_tail_state(
		std::vector<std::unique_ptr<const ast::type_parameter_node>>*
			type_parameters,
		lex::token* greater_than, lex::token* open_paren,
		std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
		lex::token* close_paren, lex::token* colon,
		std::unique_ptr<const ast::type_definition>* return_slot,
		ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::vector<std::unique_ptr<const ast::type_parameter_node>>*
		type_parameters_;
	lex::token* greater_than_;
	lex::token* open_paren_;
	std::vector<std::unique_ptr<const ast::parameter_node>>* parameters_;
	lex::token* close_paren_;
	lex::token* colon_;
	std::unique_ptr<const ast::type_definition>* return_slot_;
	ast::type_context ctx_;
	bool type_params_seen_ = false;
	bool params_started_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
};

/**
 * \brief Parses a call signature member `<TP>?(params): R?`
 *
 * A `readonly` modifier on a call signature is TS1024.
 */
class type_call_signature_state : public parser_state {
public:
	type_call_signature_state(lex::token readonly_token,
							  ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::call_signature_node> node_;
	ast::type_context ctx_;
	bool started_ = false;
};

/**
 * \brief Parses a construct signature member or a property named `new`
 *
 * Entered after the `new` keyword. When the next token is `(` or `<`
 * this is a construct signature `new <TP>?(params): R?`; otherwise
 * `new` was a property/method name and the property chain takes over.
 */
class type_construct_signature_state : public parser_state {
public:
	type_construct_signature_state(lex::token new_keyword,
								   lex::token readonly_token,
								   ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::construct_signature_node> node_;
	lex::token readonly_;
	ast::type_context ctx_;
	bool resolved_ = false;
	bool property_path_ = false;
};

/**
 * \brief Parses a method signature tail `name?<TP>?(params): R?`
 *
 * Entered (with reprocess on `(` or `<`) from the property chain once
 * the token after the name/question resolved the member as a method.
 * A `readonly` modifier on a method is TS1024.
 */
class type_method_signature_state : public parser_state {
public:
	/**
	 * \brief Take over from a property head whose next token was `(`/`<`
	 *
	 * The name (token or computed), question mark, and readonly
	 * modifier transfer from the property node; readonly on a method
	 * is TS1024.
	 */
	type_method_signature_state(
		std::unique_ptr<ast::property_signature_node> head,
		ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::method_signature_node> node_;
	ast::type_context ctx_;
	bool started_ = false;
};

/**
 * \brief Disambiguates `[` members: index signature, mapped type, or
 *        computed name
 *
 * Entered after the `[` has been consumed. `name :` is an index
 * signature and `name in` a mapped type member; anything else is a
 * computed property name over an assignment expression
 * (`[Symbol.iterator](): T`, `["key"]: T`, `[base + i]: T`). The
 * member tail (property vs method) is resolved by the property chain
 * as usual.
 */
class member_computed_or_index_state : public parser_state {
public:
	member_computed_or_index_state(lex::token open_bracket,
								   lex::token readonly_token,
								   ast::type_context ctx,
								   bool allow_mapped = true);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::type_context ctx_;
	lex::token open_bracket_;
	lex::token readonly_;
	lex::token captured_;
	std::unique_ptr<const ast::expression_node> expression_;
	bool expression_pushed_ = false;
	bool allow_mapped_;
};

/**
 * \brief Parses an accessor signature or a property named `get`/`set`
 *
 * Entered after the `get`/`set` keyword. When the next token is a
 * property name this is an accessor signature; getters take no
 * parameters (TS1054), setters take exactly one (TS1049) and no
 * return annotation (TS1095). Otherwise `get`/`set` was itself a
 * property/method name and the property chain takes over.
 */
class type_accessor_signature_state : public parser_state {
public:
	type_accessor_signature_state(lex::token accessor_keyword,
								  lex::token readonly_token,
								  ast::type_context ctx);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::accessor_signature_node> node_;
	lex::token readonly_;
	ast::type_context ctx_;
	bool name_done_ = false;
	bool params_started_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
	bool property_path_ = false;

	class name_visitor;
};

}  // namespace tscc::parse::state
