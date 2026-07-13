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

#include "binding_pattern.hpp"

using namespace tscc::parse::ast;

binding_target::binding_target(tscc::lex::token identifier)
	: identifier_(std::move(identifier)) {}

binding_target::binding_target(std::unique_ptr<const binding_pattern> pattern)
	: pattern_(std::move(pattern)) {}

binding_pattern::binding_pattern(binding_pattern::kind pattern_kind,
								 tscc::lex::token open)
	: kind_(pattern_kind), open_(std::move(open)) {}
