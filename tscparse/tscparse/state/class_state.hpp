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
#include "../ast/class_node.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a class declaration after the `class` keyword
 *
 * `class Name <TP>? [extends Expr [<Args>]] [implements A, B] { ... }`.
 * The extends clause is a left-hand-side *expression*; optional type
 * arguments follow it directly. The implements list is type-only,
 * mirroring interface heritage.
 *
 * Decorators arrive via decorated_class_state (declarations and
 * expressions) and are installed on the node there; `abstract`
 * arrives via the declaring context.
 */
class class_state : public parser_state {
public:
	/**
	 * \brief Start after the `class` keyword
	 *
	 * \param ambient whether this is an ambient declaration — member
	 *        bodies are then TS1183 and field initializers TS1039
	 */
	explicit class_state(lex::token class_keyword,
						 bool allow_anonymous = false, bool ambient = false);

	/**
	 * \brief Start with a preceding `abstract` modifier
	 */
	class_state(lex::token abstract_keyword, lex::token class_keyword,
				bool ambient = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::class_node> node_;
	bool allow_anonymous_ = false;
	bool ambient_ = false;
	bool name_done_ = false;
	bool type_params_pushed_ = false;
	bool extends_pushed_ = false;
	bool extends_done_ = false;
	bool extends_args_pushed_ = false;
	bool implements_entry_pending_ = false;
	bool body_open_ = false;
};

/**
 * \brief Parses a method signature tail into an existing method node
 *
 * `<TP>? ( params ) [: R] { body }` — or `;`/ASI for an overload
 * signature when a body is not required. Shared by class members and
 * object literal methods; completes with nullptr once written.
 */
class class_method_tail_state : public parser_state {
public:
	class_method_tail_state(ast::class_method_node* node, bool require_body,
							bool forbid_body = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::class_method_node* node_;
	bool require_body_;
	bool forbid_body_ = false;
	bool params_started_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
	bool return_done_ = false;
	bool body_pushed_ = false;
};

/**
 * \brief Parses an accessor tail into an existing accessor node
 *
 * `( params ) [: R] { body }` — or `;`/ASI for ambient/abstract
 * accessors when a body is not required. Shared by class members and
 * object literal accessors; completes with nullptr once written.
 */
class class_accessor_tail_state : public parser_state {
public:
	class_accessor_tail_state(ast::class_accessor_node* node,
							  bool require_body, bool forbid_body = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	ast::class_accessor_node* node_;
	bool require_body_;
	bool forbid_body_ = false;
	bool params_started_ = false;
	bool params_done_ = false;
	bool return_pushed_ = false;
	bool return_done_ = false;
	bool body_pushed_ = false;
};

/**
 * \brief Consumes the `class` after an `abstract` modifier
 *
 * Used by the declare and export dispatches for
 * `[declare|export] abstract class`.
 */
class abstract_class_dispatch_state : public parser_state {
public:
	explicit abstract_class_dispatch_state(lex::token abstract_keyword,
										   bool ambient = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	lex::token abstract_keyword_;
	bool ambient_ = false;
};

/**
 * \brief Dispatches one class member
 *
 * Collects member decorators first, then captures modifier keywords
 * (`public`, `private`, `protected`,
 * `static`, `readonly`, `abstract`, `override`, `declare`,
 * `accessor`, `async` — a member continuation token means the keyword
 * was the member name), then dispatches: `constructor`, `get`/`set`
 * accessors, `*` generators, `[` computed names and index signatures,
 * `static { }` blocks, and property/method names (keywords, literals,
 * and `#private` names included).
 */
class class_member_state : public parser_state {
public:
	explicit class_member_state(bool ambient = false);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	state_result dispatch_named(const lex::token& name_token);
	state_result begin_signature(bool is_constructor);
	/// Move the collected decorators onto a completing member and
	/// re-adopt their expressions under it.
	void attach_decorators(ast::class_member_node& node);

	bool ambient_ = false;
	bool expecting_ambient_initializer_ = false;
	std::vector<ast::decorator> member_decorators_;
	lex::token pending_at_;
	bool decorator_expression_pushed_ = false;
	std::vector<lex::token> modifiers_;
	lex::token pending_modifier_;
	lex::token asterisk_;
	lex::token accessor_keyword_;
	std::optional<ast::property_name> name_;
	// Computed-name scratch (mirrors member_computed_or_index_state).
	lex::token open_bracket_;
	lex::token computed_captured_;
	std::unique_ptr<const ast::expression_node> computed_expression_;
	bool computed_expression_pushed_ = false;
	bool accessor_resolved_ = false;
	std::unique_ptr<ast::class_method_node> method_;
	std::unique_ptr<ast::class_accessor_node> accessor_node_;
	std::unique_ptr<ast::class_property_node> property_;
	bool tail_pushed_ = false;
	bool property_type_pushed_ = false;
	bool property_init_pushed_ = false;
	bool index_pushed_ = false;
	bool static_block_pushed_ = false;
};

}  // namespace tscc::parse::state
