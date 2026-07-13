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
#include "expression_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief AST node for yield expressions (`yield`, `yield* iter`, `yield v`)
 *
 * Modules are strict code, so `yield` is always reserved and the parse
 * is unconditional; whether the enclosing function is a generator is a
 * later pass's concern.
 */
class yield_expression_node final : public expression_node {
public:
	yield_expression_node(lex::token yield_keyword, lex::token asterisk,
						  std::unique_ptr<const expression_node> operand);

	expression_node::kind expression_kind() const noexcept override {
		return kind::yield_expr;
	}

	/**
	 * \brief Get the `yield` keyword token
	 */
	[[nodiscard]] const lex::token& yield_keyword() const noexcept {
		return yield_;
	}

	/**
	 * \brief Get the delegating `*` token, if written
	 */
	[[nodiscard]] const lex::token& asterisk() const noexcept {
		return asterisk_;
	}

	/**
	 * \brief Get the yielded operand, or nullptr for a bare `yield`
	 */
	[[nodiscard]] const expression_node* operand() const noexcept {
		return operand_.get();
	}

private:
	lex::token yield_;
	lex::token asterisk_;
	std::unique_ptr<const expression_node> operand_;
};

/**
 * \brief AST node for meta-properties (`new.target`, `import.meta`)
 *
 * The keyword token is `new` or `import`; the name token is `target`
 * or `meta`.
 */
class meta_property_node final : public expression_node {
public:
	meta_property_node(lex::token keyword, lex::token dot, lex::token name);

	expression_node::kind expression_kind() const noexcept override {
		return kind::meta_property;
	}

	/**
	 * \brief Get the `new` / `import` keyword token
	 */
	[[nodiscard]] const lex::token& keyword() const noexcept {
		return keyword_;
	}

	/**
	 * \brief Get the `target` / `meta` name token
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

private:
	lex::token keyword_;
	lex::token dot_;
	lex::token name_;
};

/**
 * \brief AST node for dynamic import calls (`import("mod", opts?)`)
 */
class import_call_expression_node final : public expression_node {
public:
	import_call_expression_node(
		lex::token import_keyword, lex::token open_paren,
		std::vector<std::unique_ptr<const expression_node>> arguments,
		lex::token close_paren);

	expression_node::kind expression_kind() const noexcept override {
		return kind::import_call;
	}

	/**
	 * \brief Get the `import` keyword token
	 */
	[[nodiscard]] const lex::token& import_keyword() const noexcept {
		return import_;
	}

	/**
	 * \brief Get the argument expressions
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const expression_node>>&
	arguments() const noexcept {
		return arguments_;
	}

private:
	lex::token import_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const expression_node>> arguments_;
	lex::token close_paren_;
};

}  // namespace tscc::parse::ast
