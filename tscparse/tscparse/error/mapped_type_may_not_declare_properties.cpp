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

#include "mapped_type_may_not_declare_properties.hpp"

using namespace tscc;
using namespace tscc::parse;

mapped_type_may_not_declare_properties::mapped_type_may_not_declare_properties(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* mapped_type_may_not_declare_properties::what() const noexcept {
	return "A mapped type may not declare properties or methods.";
}

error_code mapped_type_may_not_declare_properties::code() const noexcept {
	return error_code::ts7061;
}
