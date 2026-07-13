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
#include "ast_node.hpp"
#include "expression/expression_node.hpp"

namespace tscc::parse::state {
class export_default_state;
class export_as_namespace_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for `export default ...`
 *
 * The payload is either an expression (`export default foo();`) or a
 * declaration (`export default function () { }`,
 * `export default class { }`); exactly one of expression() and
 * declaration() is set.
 */
class export_default_node final : public ast_node {
public:
	export_default_node(lex::token export_keyword, lex::token default_keyword);

	kind node_kind() const noexcept override { return kind::export_default; }

	/**
	 * \brief Get the `export` keyword token
	 */
	[[nodiscard]] const lex::token& export_keyword() const noexcept {
		return export_;
	}

	/**
	 * \brief Get the `default` keyword token
	 */
	[[nodiscard]] const lex::token& default_keyword() const noexcept {
		return default_;
	}

	/**
	 * \brief Get the exported expression, or nullptr
	 */
	[[nodiscard]] const expression_node* expression() const noexcept {
		return expression_.get();
	}

	/**
	 * \brief Get the exported declaration, or nullptr
	 */
	[[nodiscard]] const ast_node* declaration() const noexcept {
		return declaration_.get();
	}

private:
	friend class state::export_default_state;

	lex::token export_;
	lex::token default_;
	std::unique_ptr<const expression_node> expression_;
	std::unique_ptr<const ast_node> declaration_;
	lex::token semicolon_;
};

/**
 * \brief AST node for the UMD form `export as namespace Name;`
 */
class export_as_namespace_node final : public ast_node {
public:
	export_as_namespace_node(lex::token export_keyword, lex::token as_keyword);

	kind node_kind() const noexcept override {
		return kind::export_as_namespace;
	}

	/**
	 * \brief Get the global namespace name
	 */
	[[nodiscard]] const lex::token& name() const noexcept { return name_; }

private:
	friend class state::export_as_namespace_state;

	lex::token export_;
	lex::token as_;
	lex::token namespace_;
	lex::token name_;
	lex::token semicolon_;
};

}  // namespace tscc::parse::ast
