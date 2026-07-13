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

#include <tsclex/token.hpp>
#include "module_node.hpp"

namespace tscc::parse::state {
class declare_global_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for `declare global { ... }` augmentations
 *
 * The body is an ambient declaration scope augmenting the global
 * scope. Whether the augmentation sits directly in a module (TS2669
 * otherwise) is a later pass's concern; the parser accepts it wherever
 * `declare` is legal, as Microsoft does.
 */
class global_augmentation_node final : public module_node {
	friend class ::tscc::parse::state::declare_global_state;

public:
	global_augmentation_node(lex::token declare_keyword,
							 lex::token global_keyword);

	kind node_kind() const noexcept override {
		return kind::global_augmentation;
	}

	/**
	 * \brief Get the `declare` keyword token
	 */
	[[nodiscard]] const lex::token& declare_keyword() const noexcept {
		return declare_;
	}

	/**
	 * \brief Get the `global` keyword token
	 */
	[[nodiscard]] const lex::token& global_keyword() const noexcept {
		return global_;
	}

private:
	lex::token declare_;
	lex::token global_;
	lex::token open_brace_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
