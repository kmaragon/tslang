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
#include "../ast/interface_node.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Coordinator state for interface declarations
 *
 * Handles `interface Name<T> extends A, B.C<D> { members }` with an
 * optional `declare` prefix. Heritage entries are parsed as type
 * references; the body reuses type_object_state so interface members
 * and object type literal members stay in sync. Per Microsoft's
 * grammar checks, a second `extends` clause is TS1172 and an
 * `implements` clause on an interface is TS1176.
 */
class interface_state : public parser_state {
public:
	/**
	 * \brief Construct for bare interface declaration
	 *
	 * \param interface_keyword The `interface` keyword token
	 */
	explicit interface_state(lex::token interface_keyword);

	/**
	 * \brief Construct for declared interface (always ambient)
	 *
	 * \param declare_keyword The `declare` keyword token
	 * \param interface_keyword The `interface` keyword token
	 */
	interface_state(lex::token declare_keyword, lex::token interface_keyword);

	state_result process(parser& p, const lex::token& token) override;

	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::interface_node> node_;
	bool name_done_ = false;
	bool type_params_done_ = false;
	bool heritage_entry_pending_ = false;
	bool body_pushed_ = false;
};

}  // namespace tscc::parse::state
