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

#pragma once

#include <string>
#include <string_view>
#include "../error.hpp"

namespace tscc::parse {

/**
 * \brief Corresponds to TypeScript error TS5076:
 * "'??' and '||' operations cannot be mixed without parentheses."
 *
 * The operator pair appears in source order; Microsoft reports at the
 * start of the offending expression.
 */
class nullish_cannot_be_mixed : public parse_error {
public:
	nullish_cannot_be_mixed(const lex::source_location& location,
							std::string_view first_op,
							std::string_view second_op) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

private:
	std::string first_op_;
	std::string second_op_;
	mutable std::string message_;
};

/**
 * \brief Corresponds to TypeScript error TS17006:
 * "An unary expression with the '-' operator is not allowed in the
 * left-hand side of an exponentiation expression. Consider enclosing
 * the expression in parentheses."
 *
 * Reported at the unary operator, parameterized by it.
 */
class unary_not_allowed_in_exponentiation : public parse_error {
public:
	unary_not_allowed_in_exponentiation(
		const lex::source_location& location, std::string_view op) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

private:
	std::string op_;
	mutable std::string message_;
};

}  // namespace tscc::parse
