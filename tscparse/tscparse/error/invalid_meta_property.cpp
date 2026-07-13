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

#include "invalid_meta_property.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

invalid_meta_property::invalid_meta_property(
	const lex::source_location& location, std::string_view property,
	std::string_view keyword, std::string_view suggestion) noexcept
	: parse_error(location),
	  property_(property),
	  keyword_(keyword),
	  suggestion_(suggestion) {}

const char* invalid_meta_property::what() const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"'{}' is not a valid meta-property for keyword '{}'. Did you "
			"mean '{}'?",
			property_, keyword_, suggestion_);
	}
	return message_.c_str();
}

error_code invalid_meta_property::code() const noexcept {
	return error_code::ts17012;
}
