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
#include "../../ast/expression/expression_context.hpp"
#include "../../ast/expression/jsx_expression_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a JSX element or fragment after its opening tag token
 *
 * The lexer (in the .tsx flavor) has already resolved the `<`
 * ambiguity, scanned tag and attribute names, decoded entity
 * references in text, and guaranteed tag pairing — this state
 * assembles the token stream into the element tree: attributes
 * (string, expression, flag, and `{...spread}` forms), then either
 * `/>` or `>` children (`text`, `{expr}` containers, nested
 * elements) up to the closing tag.
 */
class jsx_element_state : public parser_state {
public:
	explicit jsx_element_state(lex::token start);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	std::unique_ptr<ast::jsx_element_expression_node> node_;
	bool in_children_ = false;
	bool attribute_expression_pushed_ = false;
	bool spread_pending_ = false;
	bool child_expression_open_ = false;
	bool child_expression_pushed_ = false;
	bool nested_pushed_ = false;
};

}  // namespace tscc::parse::state
