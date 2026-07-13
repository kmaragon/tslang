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
#include "exportable_node.hpp"
#include "parameter_node.hpp"
#include "statement/block_statement_node.hpp"
#include "type/type_definition.hpp"
#include "type/type_parameter_node.hpp"

namespace tscc::parse::state {
class function_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for function declarations
 *
 * `[async] function [*] name <TP>? ( params ) [: R] { body }`.
 * A declaration without a body is an overload signature (or an
 * ambient declaration); body() is null there.
 */
class function_node final : public exportable_node {
public:
	explicit function_node(lex::token function_keyword);

	kind node_kind() const noexcept override { return kind::function_kind; }

	/**
	 * \brief Get the `async` modifier token, if written
	 */
	[[nodiscard]] const lex::token& async_keyword() const noexcept {
		return async_;
	}

	/**
	 * \brief Get the `function` keyword token
	 */
	[[nodiscard]] const lex::token& function_keyword() const noexcept {
		return function_;
	}

	/**
	 * \brief Get the generator `*` token, if written
	 */
	[[nodiscard]] const lex::token& asterisk() const noexcept {
		return asterisk_;
	}

	/**
	 * \brief Get the function name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

	/**
	 * \brief Get the type parameters
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept {
		return type_parameters_;
	}

	/**
	 * \brief Get the parameters
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept {
		return parameters_;
	}

	/**
	 * \brief Get the return type annotation, or nullptr
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept {
		return return_type_.get();
	}

	/**
	 * \brief Get the body; nullptr for overload/ambient signatures
	 */
	[[nodiscard]] const block_statement_node* body() const noexcept {
		return body_.get();
	}

private:
	friend class state::function_state;

	lex::token async_;
	lex::token function_;
	lex::token asterisk_;
	lex::token name_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
	std::unique_ptr<const block_statement_node> body_;
	lex::token semicolon_;
};

}  // namespace tscc::parse::ast
