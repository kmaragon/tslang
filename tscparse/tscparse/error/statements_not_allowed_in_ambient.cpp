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

#include "statements_not_allowed_in_ambient.hpp"

using namespace tscc;
using namespace tscc::parse;

statements_not_allowed_in_ambient::statements_not_allowed_in_ambient(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* statements_not_allowed_in_ambient::what() const noexcept {
	return "Statements are not allowed in ambient contexts.";
}

error_code statements_not_allowed_in_ambient::code() const noexcept {
	return error_code::ts1036;
}
