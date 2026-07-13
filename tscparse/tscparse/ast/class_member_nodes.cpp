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

#include "class_member_nodes.hpp"

using namespace tscc::parse::ast;

class_method_node::class_method_node(bool is_constructor)
	: is_constructor_(is_constructor) {}

class_accessor_node::class_accessor_node(tscc::lex::token accessor_keyword)
	: accessor_(std::move(accessor_keyword)) {}

class_index_signature_node::class_index_signature_node(
	std::unique_ptr<const index_signature_node> signature)
	: signature_(std::move(signature)) {}

class_static_block_node::class_static_block_node(
	tscc::lex::token static_keyword,
	std::unique_ptr<const block_statement_node> body)
	: static_(std::move(static_keyword)), body_(std::move(body)) {}
