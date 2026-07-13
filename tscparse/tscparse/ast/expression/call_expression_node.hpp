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
#include "../type/type_definition.hpp"
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for call expressions (`f(a, b)`, `f?.(a)`)
 *
 * Spread arguments appear as spread_element_expression_node entries.
 * Explicit call type arguments ride the callee: `f<T>(x)` is a call
 * whose callee is an instantiation_expression_node.
 */
class call_expression_node final : public expression_node {
public:
	call_expression_node(std::unique_ptr<const expression_node> callee,
						 lex::token question_dot, lex::token open_paren,
						 std::vector<std::unique_ptr<const expression_node>>
							 arguments,
						 lex::token close_paren);

	expression_node::kind expression_kind() const noexcept override {
		return kind::call;
	}

	/**
	 * \brief Get the callee expression
	 */
	[[nodiscard]] const expression_node& callee() const noexcept {
		return *callee_;
	}

	/**
	 * \brief Whether the call is optional (`?.(`)
	 */
	[[nodiscard]] bool optional() const noexcept {
		return static_cast<bool>(question_dot_);
	}

	/**
	 * \brief Get the argument expressions
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const expression_node>>&
	arguments() const noexcept {
		return arguments_;
	}

private:
	std::unique_ptr<const expression_node> callee_;
	lex::token question_dot_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const expression_node>> arguments_;
	lex::token close_paren_;
};

/**
 * \brief AST node for `new` expressions (`new C`, `new C(a)`)
 *
 * The argument list is optional; new_expression_node without parens
 * has has_arguments() == false.
 */
class new_expression_node final : public expression_node {
public:
	new_expression_node(lex::token new_keyword,
						std::unique_ptr<const expression_node> callee);

	new_expression_node(lex::token new_keyword,
						std::unique_ptr<const expression_node> callee,
						lex::token open_paren,
						std::vector<std::unique_ptr<const expression_node>>
							arguments,
						lex::token close_paren);

	expression_node::kind expression_kind() const noexcept override {
		return kind::new_expr;
	}

	/**
	 * \brief Get the `new` keyword token
	 */
	[[nodiscard]] const lex::token& new_keyword() const noexcept {
		return new_;
	}

	/**
	 * \brief Get the constructed expression
	 */
	[[nodiscard]] const expression_node& callee() const noexcept {
		return *callee_;
	}

	/**
	 * \brief Whether an argument list was written
	 */
	[[nodiscard]] bool has_arguments() const noexcept {
		return static_cast<bool>(open_paren_);
	}

	/**
	 * \brief Get the argument expressions
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const expression_node>>&
	arguments() const noexcept {
		return arguments_;
	}

private:
	lex::token new_;
	std::unique_ptr<const expression_node> callee_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const expression_node>> arguments_;
	lex::token close_paren_;
};

/**
 * \brief AST node for instantiation expressions (`f<T>`)
 *
 * An expression with explicit type arguments. Standalone it is a
 * TS 4.7 instantiation expression; as a callee or template tag it
 * carries the type arguments of the call (`f<T>(x)`, `tag<T>\`s\``).
 */
class instantiation_expression_node final : public expression_node {
public:
	instantiation_expression_node(
		std::unique_ptr<const expression_node> expression,
		lex::token less_than,
		std::vector<std::unique_ptr<const type_definition>> type_arguments,
		lex::token greater_than);

	expression_node::kind expression_kind() const noexcept override {
		return kind::instantiation;
	}

	/**
	 * \brief Get the instantiated expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

	/**
	 * \brief Get the type arguments
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const type_definition>>&
	type_arguments() const noexcept {
		return type_arguments_;
	}

private:
	std::unique_ptr<const expression_node> expression_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_definition>> type_arguments_;
	lex::token greater_than_;
};

}  // namespace tscc::parse::ast
