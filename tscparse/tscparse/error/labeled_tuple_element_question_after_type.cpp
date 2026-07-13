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

#include "labeled_tuple_element_question_after_type.hpp"

using namespace tscc;
using namespace tscc::parse;

labeled_tuple_element_question_after_type::
	labeled_tuple_element_question_after_type(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* labeled_tuple_element_question_after_type::what() const noexcept {
	return "A labeled tuple element is declared as optional with a question "
		   "mark after the name and before the colon, rather than after the "
		   "type.";
}

error_code labeled_tuple_element_question_after_type::code() const noexcept {
	return error_code::ts5086;
}
