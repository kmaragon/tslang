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

#include "loop_statement_nodes.hpp"

using namespace tscc::parse::ast;

while_statement_node::while_statement_node(tscc::lex::token while_keyword)
	: while_(std::move(while_keyword)) {}

do_statement_node::do_statement_node(tscc::lex::token do_keyword)
	: do_(std::move(do_keyword)) {}

for_statement_node::for_statement_node(tscc::lex::token for_keyword)
	: for_(std::move(for_keyword)) {}
