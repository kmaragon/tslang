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
#include "../parameter_node.hpp"
#include "../type/type_definition.hpp"
#include "../type/type_parameter_node.hpp"
#include "expression_node.hpp"

namespace tscc::parse::state {
class paren_or_arrow_state;
class assignment_expression_state;
class arrow_body_state;
class async_expression_dispatch_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for arrow functions (`(a, b) => a + b`, `x => x`)
 *
 * The body is an expression or a block statement, stored as a generic
 * ast_node to admit both. A bare identifier parameter has no paren
 * tokens.
 */
class arrow_function_expression_node final : public expression_node {
public:
	arrow_function_expression_node() = default;

	expression_node::kind expression_kind() const noexcept override {
		return kind::arrow_function;
	}

	/**
	 * \brief Get the `async` modifier token, if written
	 */
	[[nodiscard]] const lex::token& async_keyword() const noexcept {
		return async_;
	}

	/**
	 * \brief Get the type parameters (`<T>(x: T) => x`); empty unless
	 *        the arrow is generic
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept {
		return type_parameters_;
	}

	/**
	 * \brief Get the parameters in source order
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept {
		return parameters_;
	}

	/**
	 * \brief Get the return type annotation (nullptr when absent)
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept {
		return return_type_.get();
	}

	/**
	 * \brief Get the `=>` token
	 */
	[[nodiscard]] const lex::token& arrow() const noexcept { return arrow_; }

	/**
	 * \brief Get the body (an expression, or a block statement later)
	 */
	[[nodiscard]] const ast_node& body() const noexcept { return *body_; }

private:
	friend class state::paren_or_arrow_state;
	friend class state::assignment_expression_state;
	friend class state::arrow_body_state;
	friend class state::async_expression_dispatch_state;

	lex::token async_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
	lex::token arrow_;
	std::unique_ptr<const ast_node> body_;
};

}  // namespace tscc::parse::ast
