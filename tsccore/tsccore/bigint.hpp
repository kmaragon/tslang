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

namespace tscc {

/**
 * \brief Integer storage for lexed numeric and bigint literal values
 *
 * KNOWN LIMITATION: TypeScript bigint literals are arbitrary
 * precision, so values beyond 64 bits do not fit this representation.
 * That is acceptable while the compiler only parses (the token also
 * preserves the source text), but code generation for bigint requires
 * an arbitrary-precision class here before literals can be evaluated.
 */
using tscc_big_int = long long;

}  // namespace tscc