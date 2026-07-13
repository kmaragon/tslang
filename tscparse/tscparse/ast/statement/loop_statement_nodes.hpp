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
#include "../expression/expression_node.hpp"
#include "statement_node.hpp"

namespace tscc::parse::state {
class while_statement_state;
class do_statement_state;
class for_statement_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for `while (cond) body`
 */
class while_statement_node final : public statement_node {
public:
	explicit while_statement_node(lex::token while_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::while_statement;
	}

	/**
	 * \brief Get the loop condition
	 */
	[[nodiscard]] const expression_node& condition() const noexcept {
		return *condition_;
	}

	/**
	 * \brief Get the loop body
	 */
	[[nodiscard]] const statement_node& body() const noexcept {
		return *body_;
	}

private:
	friend class state::while_statement_state;

	lex::token while_;
	lex::token open_paren_;
	std::unique_ptr<const expression_node> condition_;
	lex::token close_paren_;
	std::unique_ptr<const statement_node> body_;
};

/**
 * \brief AST node for `do body while (cond);`
 */
class do_statement_node final : public statement_node {
public:
	explicit do_statement_node(lex::token do_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::do_statement;
	}

	/**
	 * \brief Get the loop body
	 */
	[[nodiscard]] const statement_node& body() const noexcept {
		return *body_;
	}

	/**
	 * \brief Get the loop condition
	 */
	[[nodiscard]] const expression_node& condition() const noexcept {
		return *condition_;
	}

private:
	friend class state::do_statement_state;

	lex::token do_;
	std::unique_ptr<const statement_node> body_;
	lex::token while_;
	lex::token open_paren_;
	std::unique_ptr<const expression_node> condition_;
	lex::token close_paren_;
	lex::token semicolon_;
};

/**
 * \brief AST node for all three `for` forms
 *
 * statement_kind() distinguishes classic `for (init; cond; update)`,
 * `for (target in source)`, and `for (target of source)`.
 *
 * The init/target slot is a variable_statement_node (without a
 * semicolon) when a `var`/`let`/`const` declaration was written, or an
 * expression statement wrapper otherwise; it is null for a bare
 * `for (;;)`.
 */
class for_statement_node final : public statement_node {
public:
	explicit for_statement_node(lex::token for_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind_;
	}

	/**
	 * \brief Get the `await` of a `for await (... of ...)` loop
	 */
	[[nodiscard]] const lex::token& await_keyword() const noexcept {
		return await_;
	}

	/**
	 * \brief Get the init clause / in-of target, or nullptr
	 */
	[[nodiscard]] const ast_node* initializer() const noexcept {
		return initializer_.get();
	}

	/**
	 * \brief Get the classic-for condition, or nullptr
	 */
	[[nodiscard]] const expression_node* condition() const noexcept {
		return condition_.get();
	}

	/**
	 * \brief Get the classic-for update expression, or nullptr
	 */
	[[nodiscard]] const expression_node* update() const noexcept {
		return update_.get();
	}

	/**
	 * \brief Get the `in`/`of` source expression, or nullptr
	 */
	[[nodiscard]] const expression_node* source() const noexcept {
		return source_.get();
	}

	/**
	 * \brief Get the loop body
	 */
	[[nodiscard]] const statement_node& body() const noexcept {
		return *body_;
	}

private:
	friend class state::for_statement_state;

	statement_node::kind kind_ = kind::for_statement;
	lex::token for_;
	lex::token await_;
	lex::token open_paren_;
	std::unique_ptr<const ast_node> initializer_;
	lex::token first_semicolon_;
	std::unique_ptr<const expression_node> condition_;
	lex::token second_semicolon_;
	std::unique_ptr<const expression_node> update_;
	lex::token in_of_;
	std::unique_ptr<const expression_node> source_;
	lex::token close_paren_;
	std::unique_ptr<const statement_node> body_;
};

}  // namespace tscc::parse::ast
