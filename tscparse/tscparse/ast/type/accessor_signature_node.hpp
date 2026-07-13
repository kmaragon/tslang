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
#include <optional>
#include <tsclex/token.hpp>
#include <vector>
#include "../parameter_node.hpp"
#include "../property_name.hpp"
#include "type_definition.hpp"
#include "type_member_node.hpp"

namespace tscc::parse::state {
class type_accessor_signature_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for accessor signatures in object types
 *
 * Represents `get name(): T` and `set name(value: T)` members.
 * Parameter-count and return-annotation legality (TS1054, TS1049,
 * TS1095) is enforced at parse time.
 */
class accessor_signature_node final : public type_member_node {
	friend class ::tscc::parse::state::type_accessor_signature_state;

public:
	accessor_signature_node();

	member_kind type_member_kind() const noexcept override {
		return member_kind::accessor_signature;
	}

	/**
	 * \brief Whether this is a getter (`get`) rather than a setter
	 */
	[[nodiscard]] bool is_getter() const noexcept;

	/**
	 * \brief Get the `get`/`set` keyword token
	 */
	[[nodiscard]] const lex::token& accessor_keyword() const noexcept;

	/**
	 * \brief Get the accessor name (always a plain name today; computed
	 *        accessor names are not yet supported)
	 */
	[[nodiscard]] const property_name& name() const noexcept;

	/**
	 * \brief Get the parameters (empty for getters, one for setters)
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept;

	/**
	 * \brief Get the return type annotation (nullptr when absent;
	 *        always nullptr for setters)
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept;

private:
	lex::token accessor_keyword_;
	std::optional<property_name> name_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
};

}  // namespace tscc::parse::ast
