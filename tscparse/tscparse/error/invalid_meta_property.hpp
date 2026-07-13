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
 * \brief Corresponds to TypeScript error TS17012:
 * "'{property}' is not a valid meta-property for keyword '{keyword}'.
 * Did you mean '{suggestion}'?"
 *
 * Raised for `new.` / `import.` followed by anything other than
 * `target` / `meta`, reported at the property name.
 */
class invalid_meta_property : public parse_error {
public:
	invalid_meta_property(const lex::source_location& location,
						  std::string_view property, std::string_view keyword,
						  std::string_view suggestion) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;

private:
	std::string property_;
	std::string keyword_;
	std::string suggestion_;
	mutable std::string message_;
};

}  // namespace tscc::parse
