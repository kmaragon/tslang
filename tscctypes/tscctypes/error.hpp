/*
 * TSCC - a Typescript Compiler
 * Copyright (c) 2025-2026. Keef Aragon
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

#include <exception>
#include <cstdint>

namespace tscc {

/**
 * \brief TypeScript diagnostic error codes
 *
 * These match the official TypeScript compiler diagnostic codes
 * for compatibility and familiarity.
 */
enum class error_code : std::uint16_t {
	// Lexer errors
	ts999 = 999,
	ts1002 = 1002,
	ts1003 = 1003,
	ts1010 = 1010,
	ts1125 = 1125,
	ts1126 = 1126,
	ts1127 = 1127,
	ts1198 = 1198,
	ts1199 = 1199,
	ts1206 = 1206,
	ts1499 = 1499,
	ts1500 = 1500,
	ts1501 = 1501,
	ts1502 = 1502,
	ts6188 = 6188,
	ts6189 = 6189,
	ts17002 = 17002,
	ts17008 = 17008,
	ts17015 = 17015,
	ts18026 = 18026,

	// Parser errors
	ts1005 = 1005,
	ts1009 = 1009,
	ts1013 = 1013,
	ts1015 = 1015,
	ts1024 = 1024,
	ts1030 = 1030,
	ts1036 = 1036,
	ts1038 = 1038,
	ts1039 = 1039,
	ts1040 = 1040,
	ts1049 = 1049,
	ts1054 = 1054,
	ts1070 = 1070,
	ts1095 = 1095,
	ts1101 = 1101,
	ts1104 = 1104,
	ts1105 = 1105,
	ts1108 = 1108,
	ts1109 = 1109,
	ts1128 = 1128,
	ts1131 = 1131,
	ts1146 = 1146,
	ts1156 = 1156,
	ts1172 = 1172,
	ts1176 = 1176,
	ts1180 = 1180,
	ts1181 = 1181,
	ts1183 = 1183,
	ts1186 = 1186,
	ts1231 = 1231,
	ts1258 = 1258,
	ts1338 = 1338,
	ts1169 = 1169,
	ts1354 = 1354,
	ts1385 = 1385,
	ts1386 = 1386,
	ts1387 = 1387,
	ts1388 = 1388,
	ts1472 = 1472,
	ts1492 = 1492,
	ts2304 = 2304,
	ts2309 = 2309,
	ts2371 = 2371,
	ts2462 = 2462,
	ts2528 = 2528,
	ts2574 = 2574,
	ts2880 = 2880,
	ts5076 = 5076,
	ts5085 = 5085,
	ts5086 = 5086,
	ts7061 = 7061,
	ts17006 = 17006,
	ts17012 = 17012,
	ts18009 = 18009,
	ts18016 = 18016,
};

/**
 * \brief Base exception class for all TSCC compiler errors
 *
 * All lexer, parser, and semantic errors inherit from this class.
 */
class tscc_exception : public std::exception {
public:
	virtual ~tscc_exception() = default;

	/**
	 * \brief Get the TypeScript-compatible error code
	 */
	virtual error_code code() const noexcept = 0;
};

}  // namespace tscc