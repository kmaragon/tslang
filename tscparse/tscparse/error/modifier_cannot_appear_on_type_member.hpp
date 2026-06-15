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
 * \brief Error when a class-only modifier appears on a type member
 *
 * Corresponds to TypeScript error TS1070:
 * "'{0}' modifier cannot appear on a type member."
 */
class modifier_cannot_appear_on_type_member : public parse_error {
public:
	modifier_cannot_appear_on_type_member(
		const lex::source_location& location,
		const std::string_view& modifier) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

	/**
	 * \brief Get the offending modifier's spelling
	 */
	[[nodiscard]] const std::string& modifier() const noexcept;

private:
	std::string modifier_;
	mutable std::string message_;
};

}  // namespace tscc::parse
