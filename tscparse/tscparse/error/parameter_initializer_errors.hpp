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
 * \brief Corresponds to TypeScript error TS1015:
 * "Parameter cannot have question mark and initializer."
 *
 * Reported at the parameter, per Microsoft.
 */
class parameter_question_mark_and_initializer : public parse_error {
public:
	explicit parameter_question_mark_and_initializer(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS2371:
 * "A parameter initializer is only allowed in a function or constructor
 * implementation."
 *
 * Reported at the parameter, per Microsoft.
 */
class parameter_initializer_only_in_implementation : public parse_error {
public:
	explicit parameter_initializer_only_in_implementation(
		const lex::source_location& location) noexcept;

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

}  // namespace tscc::parse
