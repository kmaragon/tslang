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
#include "type_definition.hpp"

namespace tscc::parse::state {
class type_expression_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for conditional types (`A extends B ? C : D`)
 *
 * The check type is the type before `extends`, the extends type is the
 * constraint being tested, and the true/false types are the branches
 * selected by the conditional.
 */
class conditional_type_node final : public type_definition {
	friend class ::tscc::parse::state::type_expression_state;

public:
	conditional_type_node();

	type_definition::kind type_kind() const noexcept override {
		return kind::conditional;
	}

	/**
	 * \brief Get the type being tested (before `extends`)
	 */
	[[nodiscard]] const type_definition& check_type() const noexcept;

	/**
	 * \brief Get the `extends` keyword token
	 */
	[[nodiscard]] const lex::token& extends_keyword() const noexcept;

	/**
	 * \brief Get the constraint type (after `extends`)
	 */
	[[nodiscard]] const type_definition& extends_type() const noexcept;

	/**
	 * \brief Get the type selected when the check succeeds
	 */
	[[nodiscard]] const type_definition& true_type() const noexcept;

	/**
	 * \brief Get the type selected when the check fails
	 */
	[[nodiscard]] const type_definition& false_type() const noexcept;

private:
	std::unique_ptr<const type_definition> check_;
	lex::token extends_keyword_;
	std::unique_ptr<const type_definition> extends_type_;
	lex::token question_;
	std::unique_ptr<const type_definition> true_type_;
	lex::token colon_;
	std::unique_ptr<const type_definition> false_type_;
};

}  // namespace tscc::parse::ast
