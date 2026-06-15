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

#include <cstdint>
#include <memory>
#include <tsclex/token.hpp>
#include "type_definition.hpp"

namespace tscc::parse::state {
class type_operator_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for prefix type operators (`keyof T`, `readonly T[]`,
 *        `unique symbol`)
 *
 * Operators chain by nesting: `keyof keyof T` is a keyof node whose
 * operand is another keyof node. The parser enforces operand legality
 * (`readonly` requires an array or tuple operand, `unique` requires
 * the `symbol` keyword).
 */
class type_operator_node final : public type_definition {
	friend class ::tscc::parse::state::type_operator_state;

public:
	/**
	 * \brief Which prefix operator this node applies
	 */
	enum class operator_kind : uint8_t {
		keyof,
		readonly_kind,
		unique,
	};

	type_operator_node(lex::token operator_token, operator_kind op);

	type_definition::kind type_kind() const noexcept override {
		return kind::type_operator;
	}

	/**
	 * \brief Get the operator applied by this node
	 */
	[[nodiscard]] operator_kind op() const noexcept;

	/**
	 * \brief Get the operator keyword token
	 */
	[[nodiscard]] const lex::token& operator_token() const noexcept;

	/**
	 * \brief Get the operand type
	 */
	[[nodiscard]] const type_definition& operand() const noexcept;

private:
	lex::token operator_token_;
	operator_kind op_;
	std::unique_ptr<const type_definition> operand_;
};

}  // namespace tscc::parse::ast
