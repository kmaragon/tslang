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

#include "jump_statement_nodes.hpp"

using namespace tscc::parse::ast;

throw_statement_node::throw_statement_node(tscc::lex::token throw_keyword)
	: throw_(std::move(throw_keyword)) {}

return_statement_node::return_statement_node(tscc::lex::token return_keyword)
	: return_(std::move(return_keyword)) {}

break_continue_statement_node::break_continue_statement_node(
	tscc::lex::token keyword, bool is_break)
	: keyword_(std::move(keyword)), is_break_(is_break) {}

labeled_statement_node::labeled_statement_node(tscc::lex::token label,
											   tscc::lex::token colon)
	: label_(std::move(label)), colon_(std::move(colon)) {}
