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

#include "extends_clause_already_seen.hpp"

using namespace tscc;
using namespace tscc::parse;

extends_clause_already_seen::extends_clause_already_seen(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* extends_clause_already_seen::what() const noexcept {
	return "'extends' clause already seen.";
}

error_code extends_clause_already_seen::code() const noexcept {
	return error_code::ts1172;
}
