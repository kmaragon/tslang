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

#include "modifier_cannot_appear_on_type_member.hpp"
#include <format>

using namespace tscc;
using namespace tscc::parse;

modifier_cannot_appear_on_type_member::modifier_cannot_appear_on_type_member(
	const lex::source_location& location,
	const std::string_view& modifier) noexcept
	: parse_error(location), modifier_(modifier) {}

const char* modifier_cannot_appear_on_type_member::what() const noexcept {
	if (message_.empty()) {
		message_ = std::format(
			"'{}' modifier cannot appear on a type member.", modifier_);
	}
	return message_.c_str();
}

error_code modifier_cannot_appear_on_type_member::code() const noexcept {
	return error_code::ts1070;
}

const std::string& modifier_cannot_appear_on_type_member::modifier()
	const noexcept {
	return modifier_;
}
