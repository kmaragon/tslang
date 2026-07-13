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
#include "statement_node.hpp"

namespace tscc::parse::state {
class block_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for block statements (`{ ... }`)
 *
 * Children are statements and block-legal declarations (functions,
 * classes, interfaces, type aliases, enums), stored as generic nodes.
 */
class block_statement_node final : public statement_node {
public:
	explicit block_statement_node(lex::token open_brace);

	statement_node::kind statement_kind() const noexcept override {
		return kind::block;
	}

	/**
	 * \brief Get the contained statements and declarations
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const ast_node>>&
	statements() const noexcept {
		return statements_;
	}

private:
	friend class state::block_state;

	lex::token open_brace_;
	std::vector<std::unique_ptr<const ast_node>> statements_;
	lex::token close_brace_;
};

/**
 * \brief AST node for empty statements (`;`)
 */
class empty_statement_node final : public statement_node {
public:
	explicit empty_statement_node(lex::token semicolon);

	statement_node::kind statement_kind() const noexcept override {
		return kind::empty;
	}

private:
	lex::token semicolon_;
};

/**
 * \brief AST node for `debugger;` statements
 */
class debugger_statement_node final : public statement_node {
public:
	debugger_statement_node(lex::token debugger_keyword, lex::token semicolon);

	statement_node::kind statement_kind() const noexcept override {
		return kind::debugger;
	}

private:
	lex::token debugger_;
	lex::token semicolon_;
};

}  // namespace tscc::parse::ast
