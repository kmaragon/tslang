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

#include "block_statement_node.hpp"

using namespace tscc::parse::ast;

block_statement_node::block_statement_node(tscc::lex::token open_brace)
	: open_brace_(std::move(open_brace)) {}

empty_statement_node::empty_statement_node(tscc::lex::token semicolon)
	: semicolon_(std::move(semicolon)) {}

debugger_statement_node::debugger_statement_node(tscc::lex::token debugger_keyword,
												 tscc::lex::token semicolon)
	: debugger_(std::move(debugger_keyword)),
	  semicolon_(std::move(semicolon)) {}
