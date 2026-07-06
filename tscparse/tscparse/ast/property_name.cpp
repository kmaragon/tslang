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

#include "property_name.hpp"

using namespace tscc::parse::ast;

computed_property_name::computed_property_name(lex::token open_bracket,
											   qualified_name entity,
											   lex::token close_bracket)
	: open_bracket_(std::move(open_bracket)),
	  close_bracket_(std::move(close_bracket)),
	  entity_name_(std::move(entity)),
	  is_entity_(true) {}

computed_property_name::computed_property_name(lex::token open_bracket,
											   lex::token literal,
											   lex::token close_bracket)
	: open_bracket_(std::move(open_bracket)),
	  close_bracket_(std::move(close_bracket)),
	  literal_(std::move(literal)),
	  is_entity_(false) {}

const tscc::lex::token& computed_property_name::open_bracket() const noexcept {
	return open_bracket_;
}

const tscc::lex::token& computed_property_name::close_bracket() const noexcept {
	return close_bracket_;
}

bool computed_property_name::is_entity_name() const noexcept {
	return is_entity_;
}

const qualified_name& computed_property_name::entity_name() const noexcept {
	return entity_name_;
}

const tscc::lex::token& computed_property_name::literal() const noexcept {
	return literal_;
}

property_name::property_name(lex::token token) : token_(std::move(token)) {}

property_name::property_name(computed_property_name computed)
	: computed_(std::move(computed)) {}

bool property_name::is_computed() const noexcept {
	return computed_.has_value();
}

const tscc::lex::token& property_name::token() const noexcept {
	return token_;
}

const computed_property_name* property_name::computed() const noexcept {
	return computed_ ? &*computed_ : nullptr;
}
