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
#include <string_view>
#include <tsclex/token.hpp>
#include "ast_node.hpp"
#include "lexeme.hpp"
#include "type/type_definition.hpp"

namespace tscc::parse::state {
class parameter_state;
class type_paren_or_function_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for a single parameter in a signature
 *
 * Covers `name`, `name?: T`, `...rest: T[]`, and `this: T` parameters
 * as they appear in function types and call/construct/method
 * signatures. The type annotation is optional (an unannotated
 * parameter is implicitly any).
 */
class parameter_node final : public ast_node {
	friend class ::tscc::parse::state::parameter_state;
	friend class ::tscc::parse::state::type_paren_or_function_state;

public:
	parameter_node();

	kind node_kind() const noexcept override { return kind::parameter; }

	/**
	 * \brief Whether this is a rest parameter (`...name`)
	 */
	[[nodiscard]] bool is_rest() const noexcept;

	/**
	 * \brief Whether this parameter is optional (`name?`)
	 */
	[[nodiscard]] bool is_optional() const noexcept;

	/**
	 * \brief Whether this is a `this` parameter
	 */
	[[nodiscard]] bool is_this() const noexcept;

	/**
	 * \brief Get the parameter name as a lexeme
	 */
	[[nodiscard]] lexeme<std::string_view> name() const;

	/**
	 * \brief Get the type annotation (nullptr when unannotated)
	 */
	[[nodiscard]] const type_definition* type() const noexcept;

private:
	lex::token ellipsis_;
	lex::token name_;
	lex::token question_;
	lex::token colon_;
	std::unique_ptr<const type_definition> type_;
};

}  // namespace tscc::parse::ast
