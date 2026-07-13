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

#include "jsx_expression_node.hpp"
#include <tsclex/tokens/jsx_element_start_token.hpp>

using namespace tscc::parse::ast;

jsx_element_expression_node::jsx_element_expression_node(lex::token start)
	: start_(std::move(start)) {}

bool jsx_element_expression_node::is_fragment() const noexcept {
	struct visitor {
		bool operator()(const lex::tokens::jsx_element_start_token& tok) const {
			return tok.element_name().empty();
		}
		bool operator()(const lex::tokens::basic_token&) const {
			return false;
		}
	};
	return start_.visit(visitor{});
}
