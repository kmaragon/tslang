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

#include <cstdint>
#include "../ast_node.hpp"

namespace tscc::parse::ast {

/**
 * \brief Abstract base class for all statement nodes
 */
class statement_node : public ast_node {
public:
	/**
	 * \brief Discriminant for statement dispatch
	 */
	enum class kind : uint8_t {
		expression_statement,
		block,
		empty,
		debugger,
		variable_statement,
		if_statement,
		while_statement,
		do_statement,
		for_statement,
		for_in_statement,
		for_of_statement,
		switch_statement,
		try_statement,
		throw_statement,
		return_statement,
		break_statement,
		continue_statement,
		labeled_statement,
		// with_statement is deliberately absent — modules are strict
		// code, where `with` is illegal (TS1101 at the keyword).
	};

	~statement_node() override = default;

	ast_node::kind node_kind() const noexcept final {
		return ast_node::kind::statement;
	}

	/**
	 * \brief Get the statement kind
	 */
	[[nodiscard]] virtual statement_node::kind statement_kind()
		const noexcept = 0;

protected:
	statement_node() = default;
};

}  // namespace tscc::parse::ast
