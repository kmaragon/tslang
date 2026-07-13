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
#include "../../ast/binding_pattern.hpp"
#include "../../ast/expression/expression_node.hpp"

namespace tscc::parse {
class parser;
}

namespace tscc::parse::ast {
class object_literal_expression_node;
class array_literal_expression_node;
struct binding_element;
}  // namespace tscc::parse::ast

namespace tscc::parse::state::detail {

/**
 * \brief Re-reads cover-grammar expressions as binding patterns
 *
 * The ECMAScript cover grammar parses `({a, b = 1}) => ...` heads as
 * object/array literals first; when `=>` (or a `:` annotation after an
 * item) commits the arrow reading, the literal is re-read into the
 * binding pattern it covered, moving the tokens and initializer
 * expressions out of the cover nodes.
 *
 * from_expression returns nullptr when the expression admits no
 * pattern reading (methods, computed shorthands, non-identifier
 * values, ...) — the caller reports that error. Two rejections carry
 * their own Microsoft diagnostics — rest-not-last (TS2462) and rest
 * defaults (TS1186) — reported through the parser's deferred grammar
 * channel so speculative readings survive them.
 */
struct binding_pattern_reread {
	static std::unique_ptr<ast::binding_pattern> from_expression(
		parser& p, std::unique_ptr<const ast::expression_node> expression);

private:
	static bool fill_target(
		parser& p, std::unique_ptr<const ast::expression_node> value,
		ast::binding_element& element);
	static std::unique_ptr<ast::binding_pattern> from_object(
		parser& p,
		std::unique_ptr<const ast::object_literal_expression_node> literal);
	static std::unique_ptr<ast::binding_pattern> from_array(
		parser& p,
		std::unique_ptr<const ast::array_literal_expression_node> literal);
	static void enforce_rest_last(
		parser& p, const std::vector<ast::binding_element>& elements);
	static void reparent_elements(ast::binding_pattern& pattern);
};

}  // namespace tscc::parse::state::detail
