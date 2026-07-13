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

#include "expression_precedence_errors.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

nullish_cannot_be_mixed::nullish_cannot_be_mixed(
	const lex::source_location& location, std::string_view first_op,
	std::string_view second_op) noexcept
	: parse_error(location), first_op_(first_op), second_op_(second_op) {}

const char* nullish_cannot_be_mixed::what() const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"'{}' and '{}' operations cannot be mixed without parentheses.",
			first_op_, second_op_);
	}
	return message_.c_str();
}

error_code nullish_cannot_be_mixed::code() const noexcept {
	return error_code::ts5076;
}

unary_not_allowed_in_exponentiation::unary_not_allowed_in_exponentiation(
	const lex::source_location& location, std::string_view op) noexcept
	: parse_error(location), op_(op) {}

const char* unary_not_allowed_in_exponentiation::what() const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"An unary expression with the '{}' operator is not allowed in "
			"the left-hand side of an exponentiation expression. Consider "
			"enclosing the expression in parentheses.",
			op_);
	}
	return message_.c_str();
}

error_code unary_not_allowed_in_exponentiation::code() const noexcept {
	return error_code::ts17006;
}
