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
#include <string_view>
#include <tsclex/token.hpp>
#include "../lexeme.hpp"
#include "type_definition.hpp"

namespace tscc::parse::state {
class infer_type_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for infer declarations (`infer T`, `infer T extends U`)
 *
 * Declares a type variable bound by the extends clause of a conditional
 * type. The optional constraint restricts what the variable may infer.
 */
class infer_type_node final : public type_definition {
	friend class ::tscc::parse::state::infer_type_state;

public:
	explicit infer_type_node(lex::token infer_keyword);

	type_definition::kind type_kind() const noexcept override {
		return kind::infer;
	}

	/**
	 * \brief Get the `infer` keyword token
	 */
	[[nodiscard]] const lex::token& infer_keyword() const noexcept;

	/**
	 * \brief Get the declared type variable name as a lexeme
	 */
	[[nodiscard]] lexeme<std::string_view> name() const;

	/**
	 * \brief Get the constraint type (nullptr when no `extends` clause)
	 */
	[[nodiscard]] const type_definition* constraint() const noexcept;

private:
	lex::token infer_keyword_;
	lex::token name_;
	lex::token extends_keyword_;
	std::unique_ptr<const type_definition> constraint_;
};

}  // namespace tscc::parse::ast
