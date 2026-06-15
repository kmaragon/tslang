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
#include <string>
#include <vector>
#include <tsclex/token.hpp>
#include "../import_node.hpp"
#include "../lexeme.hpp"
#include "../qualified_name.hpp"
#include "type_definition.hpp"

namespace tscc::parse::state {
class import_type_attributes_state;
class import_type_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for import types
 *
 * Covers `import("mod")`, `import("mod").A.B`, `import("mod").X<Args>`,
 * and the typeof forms `typeof import("mod")` / `typeof import("mod").X`.
 * The qualifier is empty when the module's default shape is referenced
 * directly; type arguments are empty when no angle brackets follow.
 */
class import_type_node final : public type_definition {
	friend class ::tscc::parse::state::import_type_attributes_state;
	friend class ::tscc::parse::state::import_type_state;

public:
	import_type_node(lex::token typeof_keyword, lex::token import_keyword);

	type_definition::kind type_kind() const noexcept override {
		return kind::import_type;
	}

	/**
	 * \brief Whether this is a `typeof import(...)` query
	 */
	[[nodiscard]] bool is_type_of() const noexcept;

	/**
	 * \brief Get the `typeof` keyword token (nullptr when not a typeof form)
	 */
	[[nodiscard]] const lex::token* typeof_keyword() const noexcept;

	/**
	 * \brief Get the `import` keyword token
	 */
	[[nodiscard]] const lex::token& import_keyword() const noexcept;

	/**
	 * \brief Get the module specifier (string literal value)
	 */
	[[nodiscard]] lexeme<std::string> specifier() const;

	/**
	 * \brief Get the attributes keyword (`with`/`assert`) from the second
	 *        argument (nullptr when no attributes argument is present)
	 */
	[[nodiscard]] const lex::token* attributes_keyword() const noexcept;

	/**
	 * \brief Get the import attributes from the second argument
	 *        (empty when absent)
	 */
	[[nodiscard]] const std::vector<import_attribute>& attributes()
		const noexcept;

	/**
	 * \brief Get the dotted qualifier after the closing paren
	 *        (empty when absent)
	 */
	[[nodiscard]] const qualified_name& qualifier() const noexcept;

	/**
	 * \brief Get the type arguments (empty if no angle brackets)
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const type_definition>>&
	type_arguments() const noexcept;

private:
	lex::token typeof_keyword_;
	lex::token import_keyword_;
	lex::token open_paren_;
	lex::token specifier_;
	lex::token comma_;
	lex::token attributes_open_brace_;
	lex::token attributes_keyword_;
	lex::token attributes_colon_;
	std::vector<import_attribute> attributes_;
	lex::token attributes_close_brace_;
	lex::token close_paren_;
	qualified_name qualifier_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_definition>> type_arguments_;
	lex::token greater_than_;
};

}  // namespace tscc::parse::ast
