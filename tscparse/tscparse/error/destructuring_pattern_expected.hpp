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
 * \brief Corresponds to TypeScript error TS1180:
 * "Property destructuring pattern expected."
 */
class property_destructuring_pattern_expected : public parse_error {
public:
	explicit property_destructuring_pattern_expected(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS1181:
 * "Array element destructuring pattern expected."
 */
class array_element_destructuring_pattern_expected : public parse_error {
public:
	explicit array_element_destructuring_pattern_expected(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS1186:
 * "A rest element cannot have an initializer."
 */
class rest_element_cannot_have_initializer : public parse_error {
public:
	explicit rest_element_cannot_have_initializer(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS1013:
 * "A rest parameter or binding pattern may not have a trailing comma."
 */
class rest_may_not_have_trailing_comma : public parse_error {
public:
	explicit rest_may_not_have_trailing_comma(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS2462:
 * "A rest element must be last in a destructuring pattern."
 */
class rest_element_must_be_last : public parse_error {
public:
	explicit rest_element_must_be_last(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS1492:
 * "'using'|'await using' declarations may not have binding patterns."
 */
class using_declarations_may_not_have_binding_patterns : public parse_error {
public:
	using_declarations_may_not_have_binding_patterns(
		const lex::source_location& location,
		std::string_view keyword) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

private:
	std::string keyword_;
	mutable std::string message_;
};

}  // namespace tscc::parse
