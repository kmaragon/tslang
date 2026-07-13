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

#include "jump_statement_errors.hpp"

using namespace tscc;
using namespace tscc::parse;

continue_outside_iteration::continue_outside_iteration(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* continue_outside_iteration::what() const noexcept {
	return "A 'continue' statement can only be used within an enclosing "
		   "iteration statement.";
}

error_code continue_outside_iteration::code() const noexcept {
	return error_code::ts1104;
}

break_outside_iteration_or_switch::break_outside_iteration_or_switch(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* break_outside_iteration_or_switch::what() const noexcept {
	return "A 'break' statement can only be used within an enclosing "
		   "iteration or switch statement.";
}

error_code break_outside_iteration_or_switch::code() const noexcept {
	return error_code::ts1105;
}

return_outside_function_body::return_outside_function_body(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* return_outside_function_body::what() const noexcept {
	return "A 'return' statement can only be used within a function body.";
}

error_code return_outside_function_body::code() const noexcept {
	return error_code::ts1108;
}
