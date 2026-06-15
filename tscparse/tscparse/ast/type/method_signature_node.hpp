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
#include "../lexeme.hpp"
#include "../parameter_node.hpp"
#include "../qualified_name.hpp"
#include "type_definition.hpp"
#include "type_member_node.hpp"
#include "type_parameter_node.hpp"

namespace tscc::parse::state {
class type_method_signature_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for method signatures in object types
 *
 * Represents `name?<TP>?(params): R?` members such as
 * `f(x: number): string` and `g?(): void`.
 */
class method_signature_node final : public type_member_node {
	friend class ::tscc::parse::state::type_method_signature_state;

public:
	method_signature_node();

	member_kind type_member_kind() const noexcept override {
		return member_kind::method_signature;
	}

	/**
	 * \brief Get the method name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept;

	/**
	 * \brief Whether the method has a computed name (`[A.B](): T`)
	 *
	 * For computed literal names the literal token is in name() and
	 * computed_name() is empty.
	 */
	[[nodiscard]] bool is_computed_name() const noexcept;

	/**
	 * \brief Get the computed entity name (empty for non-computed and
	 *        computed-literal names)
	 */
	[[nodiscard]] const qualified_name& computed_name() const noexcept;

	/**
	 * \brief Whether the method is optional (`name?(...)`)
	 */
	[[nodiscard]] bool is_optional() const noexcept;

	/**
	 * \brief Get the type parameters (empty for non-generic signatures)
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept;

	/**
	 * \brief Get the parameters
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept;

	/**
	 * \brief Get the return type annotation (nullptr when absent)
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept;

private:
	lex::token computed_open_bracket_;
	qualified_name computed_name_;
	lex::token computed_close_bracket_;
	lex::token name_;
	lex::token question_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
};

}  // namespace tscc::parse::ast
