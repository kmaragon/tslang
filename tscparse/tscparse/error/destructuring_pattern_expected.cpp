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

#include "destructuring_pattern_expected.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

property_destructuring_pattern_expected::
	property_destructuring_pattern_expected(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* property_destructuring_pattern_expected::what() const noexcept {
	return "Property destructuring pattern expected.";
}

error_code property_destructuring_pattern_expected::code() const noexcept {
	return error_code::ts1180;
}

array_element_destructuring_pattern_expected::
	array_element_destructuring_pattern_expected(
		const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* array_element_destructuring_pattern_expected::what()
	const noexcept {
	return "Array element destructuring pattern expected.";
}

error_code array_element_destructuring_pattern_expected::code()
	const noexcept {
	return error_code::ts1181;
}

rest_element_cannot_have_initializer::rest_element_cannot_have_initializer(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* rest_element_cannot_have_initializer::what() const noexcept {
	return "A rest element cannot have an initializer.";
}

error_code rest_element_cannot_have_initializer::code() const noexcept {
	return error_code::ts1186;
}

rest_may_not_have_trailing_comma::rest_may_not_have_trailing_comma(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* rest_may_not_have_trailing_comma::what() const noexcept {
	return "A rest parameter or binding pattern may not have a trailing "
		   "comma.";
}

error_code rest_may_not_have_trailing_comma::code() const noexcept {
	return error_code::ts1013;
}

rest_element_must_be_last::rest_element_must_be_last(
	const lex::source_location& location) noexcept
	: parse_error(location) {}

const char* rest_element_must_be_last::what() const noexcept {
	return "A rest element must be last in a destructuring pattern.";
}

error_code rest_element_must_be_last::code() const noexcept {
	return error_code::ts2462;
}

using_declarations_may_not_have_binding_patterns::
	using_declarations_may_not_have_binding_patterns(
		const lex::source_location& location,
		std::string_view keyword) noexcept
	: parse_error(location), keyword_(keyword) {}

const char* using_declarations_may_not_have_binding_patterns::what()
	const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"'{}' declarations may not have binding patterns.", keyword_);
	}
	return message_.c_str();
}

error_code using_declarations_may_not_have_binding_patterns::code()
	const noexcept {
	return error_code::ts1492;
}
