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
#include "expression_node.hpp"

namespace tscc::parse::state {
class paren_or_arrow_state;
namespace detail {
struct binding_pattern_reread;
}
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for conditional expressions (`c ? t : f`)
 */
class conditional_expression_node final : public expression_node {
public:
	conditional_expression_node(
		std::unique_ptr<const expression_node> condition, lex::token question,
		std::unique_ptr<const expression_node> when_true, lex::token colon,
		std::unique_ptr<const expression_node> when_false);

	expression_node::kind expression_kind() const noexcept override {
		return kind::conditional;
	}

	/**
	 * \brief Get the condition expression
	 */
	[[nodiscard]] const expression_node& condition() const noexcept {
		return *condition_;
	}

	/**
	 * \brief Get the expression selected when the condition is truthy
	 */
	[[nodiscard]] const expression_node& when_true() const noexcept {
		return *when_true_;
	}

	/**
	 * \brief Get the expression selected when the condition is falsy
	 */
	[[nodiscard]] const expression_node& when_false() const noexcept {
		return *when_false_;
	}

private:
	std::unique_ptr<const expression_node> condition_;
	lex::token question_;
	std::unique_ptr<const expression_node> when_true_;
	lex::token colon_;
	std::unique_ptr<const expression_node> when_false_;
};

/**
 * \brief AST node for assignment expressions (`a = b`, `a += b`, ...)
 *
 * The operator token is the discriminant for the compound forms.
 */
class assignment_expression_node final : public expression_node {
public:
	assignment_expression_node(std::unique_ptr<const expression_node> target,
							   lex::token op,
							   std::unique_ptr<const expression_node> value);

	expression_node::kind expression_kind() const noexcept override {
		return kind::assignment;
	}

	/**
	 * \brief Get the assignment target
	 */
	[[nodiscard]] const expression_node& target() const noexcept {
		return *target_;
	}

	/**
	 * \brief Get the operator token
	 */
	[[nodiscard]] const lex::token& op() const noexcept { return op_; }

	/**
	 * \brief Get the assigned value
	 */
	[[nodiscard]] const expression_node& value() const noexcept {
		return *value_;
	}

private:
	/// paren_or_arrow_state re-reads `(a = 1)` as a defaulted parameter
	/// when `=>` follows, moving the pieces out of the cover node; the
	/// reread helper does the same for `{a = 1}` cover defaults.
	friend class state::paren_or_arrow_state;
	friend struct state::detail::binding_pattern_reread;

	std::unique_ptr<const expression_node> target_;
	lex::token op_;
	std::unique_ptr<const expression_node> value_;
};

}  // namespace tscc::parse::ast
