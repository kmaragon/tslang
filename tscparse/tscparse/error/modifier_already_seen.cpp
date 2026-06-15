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

#include "modifier_already_seen.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

modifier_already_seen::modifier_already_seen(
	const lex::source_location& location,
	const std::string_view& modifier) noexcept
	: parse_error(location), modifier_(modifier) {}

const char* modifier_already_seen::what() const noexcept {
	if (message_.empty()) {
		message_ =
			std::format("'{}' modifier already seen.", modifier_);
	}
	return message_.c_str();
}

error_code modifier_already_seen::code() const noexcept {
	return error_code::ts1030;
}

const std::string& modifier_already_seen::modifier() const noexcept {
	return modifier_;
}
