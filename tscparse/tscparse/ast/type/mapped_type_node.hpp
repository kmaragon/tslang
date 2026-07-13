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

namespace tscc::parse::state {
class type_mapped_state;
class mapped_open_bracket_state;
class mapped_key_state;
class mapped_in_state;
class mapped_constraint_state;
class mapped_name_type_state;
class mapped_suffix_state;
class mapped_value_state;
class type_object_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief AST node for mapped types (`{ [K in T as U]?: V }`)
 *
 * The readonly and question modifiers each carry an optional `+`/`-`
 * sign token. The `as` name clause and the value type are optional
 * (`{ [K in T] }` is legal).
 */
class mapped_type_node final : public type_definition {
public:
	mapped_type_node() = default;

	type_definition::kind type_kind() const noexcept override {
		return kind::mapped;
	}

	/**
	 * \brief Get the `+`/`-` sign before `readonly`, if written
	 */
	[[nodiscard]] const lex::token& readonly_sign() const noexcept {
		return readonly_sign_;
	}

	/**
	 * \brief Get the `readonly` modifier token, if written
	 */
	[[nodiscard]] const lex::token& readonly_keyword() const noexcept {
		return readonly_;
	}

	/**
	 * \brief Get the mapped type parameter name (`K`)
	 */
	[[nodiscard]] const lex::token& key_name() const noexcept {
		return key_name_;
	}

	/**
	 * \brief Get the constraint type (`T` in `[K in T]`)
	 */
	[[nodiscard]] const type_definition& constraint() const noexcept {
		return *constraint_;
	}

	/**
	 * \brief Get the `as` name clause type, or nullptr if not written
	 */
	[[nodiscard]] const type_definition* name_type() const noexcept {
		return name_type_.get();
	}

	/**
	 * \brief Get the `+`/`-` sign before `?`, if written
	 */
	[[nodiscard]] const lex::token& question_sign() const noexcept {
		return question_sign_;
	}

	/**
	 * \brief Get the `?` modifier token, if written
	 */
	[[nodiscard]] const lex::token& question() const noexcept {
		return question_;
	}

	/**
	 * \brief Get the value type, or nullptr if not written
	 */
	[[nodiscard]] const type_definition* value_type() const noexcept {
		return value_type_.get();
	}

private:
	friend class state::type_mapped_state;
	friend class state::mapped_open_bracket_state;
	friend class state::mapped_key_state;
	friend class state::mapped_in_state;
	friend class state::mapped_constraint_state;
	friend class state::mapped_name_type_state;
	friend class state::mapped_suffix_state;
	friend class state::mapped_value_state;
	friend class state::type_object_state;

	lex::token open_brace_;
	lex::token readonly_sign_;
	lex::token readonly_;
	lex::token open_bracket_;
	lex::token key_name_;
	lex::token in_;
	std::unique_ptr<const type_definition> constraint_;
	lex::token as_;
	std::unique_ptr<const type_definition> name_type_;
	lex::token close_bracket_;
	lex::token question_sign_;
	lex::token question_;
	lex::token colon_;
	std::unique_ptr<const type_definition> value_type_;
	lex::token close_brace_;
};

}  // namespace tscc::parse::ast
