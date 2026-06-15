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

#include "../error.hpp"

namespace tscc::parse {

/**
 * \brief Error when a tuple rest element carries a postfix `?` marker
 *        (`[...T?]`), making its type non-array
 *
 * Corresponds to TypeScript error TS2574:
 * "A rest element type must be an array type."
 *
 * Microsoft reports this from the checker because the optional wrapper
 * always adds `undefined` to the rest type; the shape alone guarantees
 * the error, so TSCC rejects it at parse time.
 */
class rest_element_type_must_be_array : public parse_error {
public:
	explicit rest_element_type_must_be_array(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

}  // namespace tscc::parse
