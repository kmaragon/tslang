/*
 * TSCC - a Typescript Compiler
 * Copyright (c) 2025. Keef Aragon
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

#include <string_view>
#include "../error.hpp"

namespace tscc::lex {

class no_jsx_closing_tag : public lex_error {
	std::string msg_;

public:
	no_jsx_closing_tag(const source_location& location,
					   const std::string_view& element);

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS17002:
 * "Expected corresponding JSX closing tag for '{0}'."
 *
 * Raised at the closing tag when its name matches neither the open
 * element nor that element's parent.
 */
class expected_jsx_closing_tag : public lex_error {
	std::string msg_;

public:
	expected_jsx_closing_tag(const source_location& location,
							 const std::string_view& element);

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

/**
 * \brief Corresponds to TypeScript error TS17015:
 * "Expected corresponding closing tag for JSX fragment."
 */
class no_jsx_fragment_closing_tag : public lex_error {
public:
	explicit no_jsx_fragment_closing_tag(const source_location& location);

	const char* what() const noexcept override;

	error_code code() const noexcept override;
};

}  // namespace tscc::lex
