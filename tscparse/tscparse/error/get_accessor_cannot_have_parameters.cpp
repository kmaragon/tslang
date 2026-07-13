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

#include "get_accessor_cannot_have_parameters.hpp"

using namespace tscc;
using namespace tscc::parse;

get_accessor_cannot_have_parameters::get_accessor_cannot_have_parameters(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* get_accessor_cannot_have_parameters::what() const noexcept {
	return "A 'get' accessor cannot have parameters.";
}

error_code get_accessor_cannot_have_parameters::code() const noexcept {
	return error_code::ts1054;
}
