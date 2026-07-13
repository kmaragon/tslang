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
#include <vector>
#include <tsclex/token.hpp>
#include "ast_node.hpp"
#include "binding_pattern.hpp"
#include "decorator.hpp"
#include "expression/expression_node.hpp"
#include "lexeme.hpp"
#include "type/type_definition.hpp"

namespace tscc::parse::state {
class parameter_state;
class type_paren_or_function_state;
class paren_or_arrow_state;
class assignment_expression_state;
class async_expression_dispatch_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for a single parameter in a signature
 *
 * Covers `name`, `name?: T`, `...rest: T[]`, and `this: T` parameters
 * as they appear in function types and call/construct/method
 * signatures, plus destructuring parameters (`{ a, b }: T`) which bind
 * a pattern instead of a name — check pattern() first; name() is
 * empty for that form. The type annotation is optional (an
 * unannotated parameter is implicitly any).
 */
class parameter_node final : public ast_node {
	friend class ::tscc::parse::state::parameter_state;
	friend class ::tscc::parse::state::type_paren_or_function_state;
	friend class ::tscc::parse::state::paren_or_arrow_state;
	friend class ::tscc::parse::state::assignment_expression_state;
	friend class ::tscc::parse::state::async_expression_dispatch_state;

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
	 * \brief Get the destructuring pattern, or nullptr for named
	 *        parameters
	 */
	[[nodiscard]] const binding_pattern* pattern() const noexcept {
		return pattern_.get();
	}

	/**
	 * \brief Get the type annotation (nullptr when unannotated)
	 */
	[[nodiscard]] const type_definition* type() const noexcept;

	/**
	 * \brief Get the default value initializer (nullptr when absent)
	 *
	 * Only legal in function and constructor implementations; signature
	 * contexts reject the `=` with TS2371 before it can reach this node.
	 */
	[[nodiscard]] const expression_node* initializer() const noexcept {
		return initializer_.get();
	}

	/**
	 * \brief Get the decorators in source order
	 *
	 * Parameter decorators parse under either decorator flavor;
	 * whether they are legal (experimentalDecorators) is a later
	 * pass's concern.
	 */
	[[nodiscard]] const std::vector<decorator>& decorators() const noexcept {
		return decorators_;
	}

	/**
	 * \brief Get the parameter-property modifiers
	 *
	 * Only constructors accept these (`constructor(private readonly
	 * x: T)`); empty everywhere else.
	 */
	[[nodiscard]] const std::vector<lex::token>& modifiers() const noexcept {
		return modifiers_;
	}

private:
	std::vector<decorator> decorators_;
	std::vector<lex::token> modifiers_;
	lex::token ellipsis_;
	lex::token name_;
	std::unique_ptr<const binding_pattern> pattern_;
	lex::token question_;
	lex::token colon_;
	std::unique_ptr<const type_definition> type_;
	lex::token eq_;
	std::unique_ptr<const expression_node> initializer_;
};

}  // namespace tscc::parse::ast
