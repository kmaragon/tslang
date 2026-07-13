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
#include "../binding_pattern.hpp"
#include "../expression/expression_node.hpp"
#include "../type/type_definition.hpp"
#include "statement_node.hpp"

namespace tscc::parse::state {
class variable_statement_state;
class variable_declarator_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief One declarator in a variable statement
 *
 * `name`, `name!`, `name: T`, `name = init`, and combinations. The
 * definite-assignment `!` is only legal with a type annotation and no
 * initializer; enforced by later passes. Destructuring declarators
 * (`const { a, b } = x`) bind a pattern instead of a name — check
 * pattern first; name is empty for that form.
 */
struct variable_declarator {
	/// The binding name; empty when a pattern binds instead
	lex::token name;
	/// The destructuring pattern, or null for a named binding
	std::unique_ptr<const binding_pattern> pattern;
	/// The definite-assignment `!`, if written
	lex::token exclamation;
	/// The `:` before the annotation, if written
	lex::token colon;
	/// The type annotation, or null
	std::unique_ptr<const type_definition> type;
	/// The `=` before the initializer, if written
	lex::token eq;
	/// The initializer, or null
	std::unique_ptr<const expression_node> initializer;
};

/**
 * \brief AST node for variable statements (`let a = 1, b: T;`)
 *
 * The keyword token distinguishes `var`, `let`, `const`, and `using`;
 * `await using` declarations carry the `await` in await_keyword().
 */
class variable_statement_node final : public statement_node {
public:
	explicit variable_statement_node(lex::token keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::variable_statement;
	}

	/**
	 * \brief Get the `var`/`let`/`const`/`using` keyword
	 */
	[[nodiscard]] const lex::token& keyword() const noexcept {
		return keyword_;
	}

	/**
	 * \brief Get the `await` of an `await using` declaration
	 */
	[[nodiscard]] const lex::token& await_keyword() const noexcept {
		return await_keyword_;
	}

	/**
	 * \brief Get the declarators in source order
	 */
	[[nodiscard]] const std::vector<variable_declarator>& declarators()
		const noexcept {
		return declarators_;
	}

	/**
	 * \brief Get the `export` keyword token; empty unless exported
	 */
	[[nodiscard]] const lex::token& export_keyword() const noexcept {
		return export_keyword_;
	}

	/**
	 * \brief Set the `export` keyword (export_state)
	 */
	void set_export_keyword(lex::token token) noexcept {
		export_keyword_ = std::move(token);
	}

	/**
	 * \brief Get the `declare` keyword token; empty unless ambient
	 */
	[[nodiscard]] const lex::token& declare_keyword() const noexcept {
		return declare_keyword_;
	}

	/**
	 * \brief Set the `declare` keyword (declare_state)
	 */
	void set_declare_keyword(lex::token token) noexcept {
		declare_keyword_ = std::move(token);
	}

private:
	friend class state::variable_statement_state;
	friend class state::variable_declarator_state;

	lex::token export_keyword_;
	lex::token declare_keyword_;
	lex::token await_keyword_;
	lex::token keyword_;
	std::vector<variable_declarator> declarators_;
	lex::token semicolon_;
};

}  // namespace tscc::parse::ast
