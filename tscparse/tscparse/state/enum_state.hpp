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
#include "../ast/enum_node.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses an enum declaration after the `enum` keyword
 *
 * `[const] enum Name { A, B = expr, "c" = expr }`. Member names are
 * identifiers, keywords, or string literals; initializers are
 * assignment expressions; trailing commas are fine.
 */
class enum_state : public parser_state {
public:
	enum_state(lex::token const_keyword, lex::token enum_keyword);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::enum_node> node_;
	bool name_done_ = false;
	bool body_open_ = false;
	bool member_open_ = false;
	bool initializer_pushed_ = false;
};

}  // namespace tscc::parse::state
