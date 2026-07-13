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

#include "token.hpp"
#include <memory>
#include <new>

using namespace tscc::lex;

// The special members live out of line on purpose: each is a generated
// switch over every token type, and defining them here emits exactly
// one copy in the whole program instead of a weak copy per translation
// unit.

token::token(const token& other) {
	construct_from(other);
}

token::token(token&& other) noexcept {
	construct_from(std::move(other));
}

token& token::operator=(const token& other) {
	if (this != &other) {
		destroy();
		construct_from(other);
	}
	return *this;
}

token& token::operator=(token&& other) noexcept {
	if (this != &other) {
		destroy();
		construct_from(std::move(other));
	}
	return *this;
}

token::~token() {
	destroy();
}

void token::destroy() noexcept {
	switch (kind_) {
#define TSCC_TOKEN_DESTROY(t)                            \
	case token_kind::t:                                  \
		std::destroy_at(                                 \
			std::launder(reinterpret_cast<tokens::t*>(storage_))); \
		break;
		TSCC_FOR_EACH_TOKEN(TSCC_TOKEN_DESTROY)
#undef TSCC_TOKEN_DESTROY
		case token_kind::undefined:
			break;
	}
	kind_ = token_kind::undefined;
	base_ = nullptr;
}

void token::construct_from(const token& other) {
	switch (other.kind_) {
#define TSCC_TOKEN_COPY(t)                           \
	case token_kind::t:                              \
		base_ = ::new (static_cast<void*>(storage_)) \
			tokens::t(*std::launder(                 \
				reinterpret_cast<const tokens::t*>(other.storage_))); \
		break;
		TSCC_FOR_EACH_TOKEN(TSCC_TOKEN_COPY)
#undef TSCC_TOKEN_COPY
		case token_kind::undefined:
			base_ = nullptr;
			break;
	}
	kind_ = other.kind_;
	location_ = other.location_;
}

void token::construct_from(token&& other) noexcept {
	switch (other.kind_) {
#define TSCC_TOKEN_MOVE(t)                           \
	case token_kind::t:                              \
		base_ = ::new (static_cast<void*>(storage_)) \
			tokens::t(std::move(*std::launder(       \
				reinterpret_cast<tokens::t*>(other.storage_)))); \
		break;
		TSCC_FOR_EACH_TOKEN(TSCC_TOKEN_MOVE)
#undef TSCC_TOKEN_MOVE
		case token_kind::undefined:
			base_ = nullptr;
			break;
	}
	kind_ = other.kind_;
	location_ = other.location_;
	// The source keeps its (moved-from) payload, like a moved-from
	// variant; undefine() releases it eagerly if wanted.
}

tokens::basic_token& token::operator*() noexcept {
	return *base_;
}

const tokens::basic_token& token::operator*() const noexcept {
	return *base_;
}

tokens::basic_token* token::operator->() noexcept {
	return base_;
}

const tokens::basic_token* token::operator->() const noexcept {
	return base_;
}

const source_location& token::location() const noexcept {
	return location_;
}

bool token::undefined() const noexcept {
	return kind_ == token_kind::undefined;
}

token::operator bool() const noexcept {
	return !undefined();
}

void token::undefine() {
	destroy();
}

bool token::operator==(const tscc::lex::token& other) const {
	if (kind_ != other.kind_)
		return false;

	switch (kind_) {
#define TSCC_TOKEN_EQ(t)                                       \
	case token_kind::t:                                        \
		return *std::launder(                                  \
				   reinterpret_cast<const tokens::t*>(storage_)) == \
			   *std::launder(                                  \
				   reinterpret_cast<const tokens::t*>(other.storage_));
		TSCC_FOR_EACH_TOKEN(TSCC_TOKEN_EQ)
#undef TSCC_TOKEN_EQ
		case token_kind::undefined:
			break;
	}
	return true;
}

bool token::operator!=(const tscc::lex::token& other) const {
	return !operator==(other);
}

const char* token_undefined::what() const noexcept {
	return "Token is undefined";
}
