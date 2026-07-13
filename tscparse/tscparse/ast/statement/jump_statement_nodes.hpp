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
class throw_statement_state;
class return_statement_state;
class break_continue_statement_state;
class labeled_or_expression_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for `throw expr;`
 */
class throw_statement_node final : public statement_node {
public:
	explicit throw_statement_node(lex::token throw_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::throw_statement;
	}

	/**
	 * \brief Get the thrown expression
	 */
	[[nodiscard]] const expression_node& expression() const noexcept {
		return *expression_;
	}

private:
	friend class state::throw_statement_state;

	lex::token throw_;
	std::unique_ptr<const expression_node> expression_;
	lex::token semicolon_;
};

/**
 * \brief AST node for `return [expr];`
 */
class return_statement_node final : public statement_node {
public:
	explicit return_statement_node(lex::token return_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::return_statement;
	}

	/**
	 * \brief Get the returned expression, or nullptr
	 */
	[[nodiscard]] const expression_node* expression() const noexcept {
		return expression_.get();
	}

private:
	friend class state::return_statement_state;

	lex::token return_;
	std::unique_ptr<const expression_node> expression_;
	lex::token semicolon_;
};

/**
 * \brief AST node for `break [label];` and `continue [label];`
 *
 * The keyword token is the discriminant; statement_kind() reflects it.
 */
class break_continue_statement_node final : public statement_node {
public:
	explicit break_continue_statement_node(lex::token keyword, bool is_break);

	statement_node::kind statement_kind() const noexcept override {
		return is_break_ ? kind::break_statement : kind::continue_statement;
	}

	/**
	 * \brief Get the target label; empty when omitted
	 */
	[[nodiscard]] const lex::token& label() const noexcept { return label_; }

private:
	friend class state::break_continue_statement_state;

	lex::token keyword_;
	lex::token label_;
	lex::token semicolon_;
	bool is_break_;
};

/**
 * \brief AST node for `label: statement`
 */
class labeled_statement_node final : public statement_node {
public:
	labeled_statement_node(lex::token label, lex::token colon);

	statement_node::kind statement_kind() const noexcept override {
		return kind::labeled_statement;
	}

	/**
	 * \brief Get the label token
	 */
	[[nodiscard]] const lex::token& label() const noexcept { return label_; }

	/**
	 * \brief Get the labeled statement
	 */
	[[nodiscard]] const statement_node& statement() const noexcept {
		return *statement_;
	}

private:
	friend class state::labeled_or_expression_state;

	lex::token label_;
	lex::token colon_;
	std::unique_ptr<const statement_node> statement_;
};

}  // namespace tscc::parse::ast
