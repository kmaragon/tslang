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

#include "rest_element_type_must_be_array.hpp"

using namespace tscc;
using namespace tscc::parse;

rest_element_type_must_be_array::rest_element_type_must_be_array(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* rest_element_type_must_be_array::what() const noexcept {
	return "A rest element type must be an array type.";
}

error_code rest_element_type_must_be_array::code() const noexcept {
	return error_code::ts2574;
}
