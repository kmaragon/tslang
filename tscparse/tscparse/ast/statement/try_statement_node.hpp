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
#include "../binding_pattern.hpp"
#include "../type/type_definition.hpp"
#include "block_statement_node.hpp"

namespace tscc::parse::state {
class try_statement_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for `try { } catch (e) { } finally { }`
 *
 * The catch binding is optional (`catch { }`), as is its type
 * annotation (only `any`/`unknown` are legal there — later-pass
 * concern). At least one of catch/finally is present. A destructuring
 * catch (`catch ({ message })`) binds a pattern instead of a name —
 * check catch_pattern() first; catch_binding() is empty for that form.
 */
class try_statement_node final : public statement_node {
public:
	explicit try_statement_node(lex::token try_keyword);

	statement_node::kind statement_kind() const noexcept override {
		return kind::try_statement;
	}

	/**
	 * \brief Get the try block
	 */
	[[nodiscard]] const block_statement_node& try_block() const noexcept {
		return *try_block_;
	}

	/**
	 * \brief Get the catch block, or nullptr
	 */
	[[nodiscard]] const block_statement_node* catch_block() const noexcept {
		return catch_block_.get();
	}

	/**
	 * \brief Get the catch binding name; empty when omitted
	 */
	[[nodiscard]] const lex::token& catch_binding() const noexcept {
		return catch_binding_;
	}

	/**
	 * \brief Get the destructuring catch pattern, or nullptr
	 */
	[[nodiscard]] const binding_pattern* catch_pattern() const noexcept {
		return catch_pattern_.get();
	}

	/**
	 * \brief Get the catch binding annotation, or nullptr
	 */
	[[nodiscard]] const type_definition* catch_type() const noexcept {
		return catch_type_.get();
	}

	/**
	 * \brief Get the finally block, or nullptr
	 */
	[[nodiscard]] const block_statement_node* finally_block() const noexcept {
		return finally_block_.get();
	}

private:
	friend class state::try_statement_state;

	lex::token try_;
	std::unique_ptr<const block_statement_node> try_block_;
	lex::token catch_;
	lex::token catch_open_paren_;
	lex::token catch_binding_;
	std::unique_ptr<const binding_pattern> catch_pattern_;
	lex::token catch_colon_;
	std::unique_ptr<const type_definition> catch_type_;
	lex::token catch_close_paren_;
	std::unique_ptr<const block_statement_node> catch_block_;
	lex::token finally_;
	std::unique_ptr<const block_statement_node> finally_block_;
};

}  // namespace tscc::parse::ast
