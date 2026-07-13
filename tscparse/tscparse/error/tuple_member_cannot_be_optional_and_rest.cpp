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

#include "tuple_member_cannot_be_optional_and_rest.hpp"

using namespace tscc;
using namespace tscc::parse;

tuple_member_cannot_be_optional_and_rest::
	tuple_member_cannot_be_optional_and_rest(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* tuple_member_cannot_be_optional_and_rest::what() const noexcept {
	return "A tuple member cannot be both optional and rest.";
}

error_code tuple_member_cannot_be_optional_and_rest::code() const noexcept {
	return error_code::ts5085;
}
