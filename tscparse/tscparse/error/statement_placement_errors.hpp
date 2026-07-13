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
 * \brief Corresponds to TypeScript error TS1101:
 * "'with' statements are not allowed in strict mode."
 *
 * Modules are always strict, so TSCC rejects `with` at the keyword.
 */
class with_statements_not_allowed : public parse_error {
public:
	explicit with_statements_not_allowed(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS1156:
 * "'let'|'const'|'using' declarations can only be declared inside a
 * block."
 *
 * Raised when a lexical declaration appears as the lone body of an
 * `if`/`else`/loop/label rather than inside a block.
 */
class declaration_only_inside_block : public parse_error {
public:
	declaration_only_inside_block(const lex::source_location& location,
								  std::string_view keyword) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

private:
	std::string keyword_;
	mutable std::string message_;
};

}  // namespace tscc::parse
