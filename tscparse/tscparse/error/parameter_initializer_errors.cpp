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

#include "parameter_initializer_errors.hpp"

using namespace tscc;
using namespace tscc::parse;

parameter_question_mark_and_initializer::
	parameter_question_mark_and_initializer(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* parameter_question_mark_and_initializer::what() const noexcept {
	return "Parameter cannot have question mark and initializer.";
}

error_code parameter_question_mark_and_initializer::code() const noexcept {
	return error_code::ts1015;
}

parameter_initializer_only_in_implementation::
	parameter_initializer_only_in_implementation(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* parameter_initializer_only_in_implementation::what()
	const noexcept {
	return "A parameter initializer is only allowed in a function or "
		   "constructor implementation.";
}

error_code parameter_initializer_only_in_implementation::code()
	const noexcept {
	return error_code::ts2371;
}
