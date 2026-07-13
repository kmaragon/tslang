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
#include "class_member_nodes.hpp"
#include "expression/expression_node.hpp"
#include "decorator.hpp"
#include "exportable_node.hpp"
#include "type/type_definition.hpp"
#include "type/type_parameter_node.hpp"
#include "type/type_reference_node.hpp"

namespace tscc::parse::state {
class class_state;
class class_body_state;
class decorated_class_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for class declarations
 *
 * `[abstract] class Name <TP>? [extends Expr<Args>?]
 * [implements A, B] { members }`. The extends clause is an
 * expression (any constructable value), unlike the type-only
 * implements list.
 */
class class_node final : public exportable_node {
public:
	explicit class_node(lex::token class_keyword);

	kind node_kind() const noexcept override { return kind::class_kind; }

	/**
	 * \brief Get the decorators in source order
	 */
	[[nodiscard]] const std::vector<decorator>& decorators() const noexcept {
		return decorators_;
	}

	/**
	 * \brief Get the `abstract` modifier token, if written
	 */
	[[nodiscard]] const lex::token& abstract_keyword() const noexcept {
		return abstract_;
	}

	/**
	 * \brief Get the `class` keyword token
	 */
	[[nodiscard]] const lex::token& class_keyword() const noexcept {
		return class_;
	}

	/**
	 * \brief Get the class name token; empty for class expressions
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
	 * \brief Get the extends expression, or nullptr
	 */
	[[nodiscard]] const expression_node* extends_expression() const noexcept {
		return extends_expression_.get();
	}

	/**
	 * \brief Get the extends type arguments (`class A extends B<T>`)
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const type_definition>>&
	extends_type_arguments() const noexcept {
		return extends_type_arguments_;
	}

	/**
	 * \brief Get the implements heritage entries
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_reference_node>>&
	implements() const noexcept {
		return implements_;
	}

	/**
	 * \brief Get the class members in source order
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const class_member_node>>&
	members() const noexcept {
		return members_;
	}

private:
	friend class state::class_state;
	friend class state::class_body_state;
	friend class state::decorated_class_state;

	std::vector<decorator> decorators_;

	lex::token abstract_;
	lex::token class_;
	lex::token name_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token extends_keyword_;
	std::unique_ptr<const expression_node> extends_expression_;
	lex::token extends_less_than_;
	std::vector<std::unique_ptr<const type_definition>> extends_type_arguments_;
	lex::token extends_greater_than_;
	lex::token implements_keyword_;
	std::vector<std::unique_ptr<const type_reference_node>> implements_;
	lex::token open_brace_;
	std::vector<std::unique_ptr<const class_member_node>> members_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
