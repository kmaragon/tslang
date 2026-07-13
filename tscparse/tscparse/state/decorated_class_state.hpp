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
#include "../ast/decorator.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Collects `@dec` decorators and the class they decorate
 *
 * Entered on the first `@`. Each decorator expression is a
 * left-hand-side expression; after the list, only a class may follow
 * (`class`, `abstract class`, or — at module scope — `export [abstract]
 * class`); anything else is TS1206 at the first `@`. The collected
 * decorators are installed on the resulting class node.
 */
class decorated_class_state : public parser_state {
public:
	/**
	 * \param allow_export whether `export` may follow the decorators
	 *        (`@dec export class` — module scope only)
	 * \param allow_anonymous whether the class name may be omitted
	 *        (decorated class expressions)
	 */
	decorated_class_state(const lex::token& at, bool allow_export,
						  bool allow_anonymous);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::vector<ast::decorator> decorators_;
	lex::token first_at_;
	lex::token pending_at_;
	bool allow_export_;
	bool allow_anonymous_;
	bool expression_pushed_ = false;
	bool target_pushed_ = false;
};

}  // namespace tscc::parse::state
