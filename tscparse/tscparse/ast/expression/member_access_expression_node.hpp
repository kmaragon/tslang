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

namespace tscc::parse::ast {

/**
 * \brief AST node for property access (`a.b`, `a?.b`, `a.#b`)
 *
 * The accessor token is `.` or `?.`; the name may be any identifier,
 * keyword, or private identifier.
 */
class member_access_expression_node final : public expression_node {
public:
	member_access_expression_node(
		std::unique_ptr<const expression_node> object, lex::token accessor,
		lex::token name);

	expression_node::kind expression_kind() const noexcept override {
		return kind::member_access;
	}

	/**
	 * \brief Get the object expression
	 */
	[[nodiscard]] const expression_node& object() const noexcept {
		return *object_;
	}

	/**
	 * \brief Get the `.` or `?.` token
	 */
	[[nodiscard]] const lex::token& accessor() const noexcept {
		return accessor_;
	}

	/**
	 * \brief Whether the access is optional (`?.`)
	 */
	[[nodiscard]] bool optional() const noexcept;

	/**
	 * \brief Get the property name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

private:
	std::unique_ptr<const expression_node> object_;
	lex::token accessor_;
	lex::token name_;
};

/**
 * \brief AST node for element access (`a[i]`, `a?.[i]`)
 */
class element_access_expression_node final : public expression_node {
public:
	element_access_expression_node(
		std::unique_ptr<const expression_node> object, lex::token question_dot,
		lex::token open_bracket, std::unique_ptr<const expression_node> index,
		lex::token close_bracket);

	expression_node::kind expression_kind() const noexcept override {
		return kind::element_access;
	}

	/**
	 * \brief Get the object expression
	 */
	[[nodiscard]] const expression_node& object() const noexcept {
		return *object_;
	}

	/**
	 * \brief Whether the access is optional (`?.[`)
	 */
	[[nodiscard]] bool optional() const noexcept {
		return static_cast<bool>(question_dot_);
	}

	/**
	 * \brief Get the index expression
	 */
	[[nodiscard]] const expression_node& index() const noexcept {
		return *index_;
	}

private:
	std::unique_ptr<const expression_node> object_;
	lex::token question_dot_;
	lex::token open_bracket_;
	std::unique_ptr<const expression_node> index_;
	lex::token close_bracket_;
};

}  // namespace tscc::parse::ast
