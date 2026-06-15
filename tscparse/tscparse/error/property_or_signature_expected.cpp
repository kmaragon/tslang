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

#include "property_or_signature_expected.hpp"

using namespace tscc;
using namespace tscc::parse;

property_or_signature_expected::property_or_signature_expected(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* property_or_signature_expected::what() const noexcept {
	return "Property or signature expected.";
}

error_code property_or_signature_expected::code() const noexcept {
	return error_code::ts1131;
}
