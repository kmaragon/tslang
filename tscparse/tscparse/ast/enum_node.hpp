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
#include "expression/expression_node.hpp"
#include "exportable_node.hpp"

namespace tscc::parse::state {
class enum_state;
}

namespace tscc::parse::ast {

/**
 * \brief One enum member: `Name`, `Name = expr`, `"name" = expr`
 */
struct enum_member {
	/// The member name: an identifier, keyword, or string literal
	lex::token name;
	/// The `=` before the initializer, if written
	lex::token eq;
	/// The initializer, or null (auto-numbered)
	std::unique_ptr<const expression_node> initializer;
};

/**
 * \brief AST node for enum declarations (`[const] enum E { A, B = 2 }`)
 */
class enum_node final : public exportable_node {
public:
	enum_node(lex::token const_keyword, lex::token enum_keyword);

	kind node_kind() const noexcept override { return kind::enum_kind; }

	/**
	 * \brief Get the `const` modifier token, if written
	 */
	[[nodiscard]] const lex::token& const_keyword() const noexcept {
		return const_;
	}

	/**
	 * \brief Get the enum name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

	/**
	 * \brief Get the members in source order
	 */
	[[nodiscard]] const std::vector<enum_member>& members() const noexcept {
		return members_;
	}

private:
	friend class state::enum_state;

	lex::token const_;
	lex::token enum_;
	lex::token name_;
	lex::token open_brace_;
	std::vector<enum_member> members_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
