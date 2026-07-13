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
 * \brief Corresponds to TypeScript error TS1169:
 * "A computed property name in an interface must refer to an expression
 * whose type is a literal type or a 'unique symbol' type."
 *
 * Thrown for `[K in T]` in an interface body: unlike a type literal,
 * an interface never takes the mapped type path — Microsoft parses the
 * name as an `in`-expression and reports TS1169 from the checker; an
 * `in` expression is always boolean-typed, so the failure is
 * deterministic and TSCC rejects at parse time.
 */
class computed_property_name_in_interface_must_be_literal
	: public parse_error {
public:
	explicit computed_property_name_in_interface_must_be_literal(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

}  // namespace tscc::parse
