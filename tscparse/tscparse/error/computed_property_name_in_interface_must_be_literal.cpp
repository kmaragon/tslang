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

#include "computed_property_name_in_interface_must_be_literal.hpp"

using namespace tscc;
using namespace tscc::parse;

computed_property_name_in_interface_must_be_literal::
	computed_property_name_in_interface_must_be_literal(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* computed_property_name_in_interface_must_be_literal::what()
	const noexcept {
	return "A computed property name in an interface must refer to an "
		   "expression whose type is a literal type or a 'unique symbol' "
		   "type.";
}

error_code computed_property_name_in_interface_must_be_literal::code()
	const noexcept {
	return error_code::ts1169;
}
