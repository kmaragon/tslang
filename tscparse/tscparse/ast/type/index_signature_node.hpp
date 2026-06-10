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

#include <memory>
#include <tsclex/token.hpp>
#include "type_definition.hpp"
#include "type_member_node.hpp"

namespace tscc::parse::state {
class type_index_signature_state;
class index_signature_open_bracket_state;
class index_signature_key_name_state;
class index_signature_key_colon_state;
class index_signature_key_type_state;
class index_signature_value_colon_state;
class index_signature_value_type_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for an index signature: `readonly? [ key : KeyType ] : ValueType`
 */
class index_signature_node final : public type_member_node {
	friend class ::tscc::parse::state::type_index_signature_state;
	friend class ::tscc::parse::state::index_signature_open_bracket_state;
	friend class ::tscc::parse::state::index_signature_key_name_state;
	friend class ::tscc::parse::state::index_signature_key_colon_state;
	friend class ::tscc::parse::state::index_signature_key_type_state;
	friend class ::tscc::parse::state::index_signature_value_colon_state;
	friend class ::tscc::parse::state::index_signature_value_type_state;

public:
	index_signature_node() = default;

	member_kind type_member_kind() const noexcept override {
		return member_kind::index_signature;
	}

	/**
	 * \brief Get the readonly modifier token if present
	 */
	[[nodiscard]] const lex::token* readonly_keyword() const noexcept;

	/**
	 * \brief Get the key parameter name token (e.g. `key` in `[key: string]`)
	 */
	[[nodiscard]] const lex::token& key_name() const noexcept;

	/**
	 * \brief Get the key type (e.g. `string` in `[key: string]`)
	 */
	[[nodiscard]] const type_definition& key_type() const noexcept;

	/**
	 * \brief Get the value type (e.g. `MyClass` in `[key: string]: MyClass`)
	 */
	[[nodiscard]] const type_definition& value_type() const noexcept;

private:
	lex::token readonly_;
	lex::token open_bracket_;
	lex::token key_name_;
	lex::token key_colon_;
	std::unique_ptr<const type_definition> key_type_;
	lex::token close_bracket_;
	lex::token colon_;
	std::unique_ptr<const type_definition> value_type_;
};

}  // namespace tscc::parse::ast
