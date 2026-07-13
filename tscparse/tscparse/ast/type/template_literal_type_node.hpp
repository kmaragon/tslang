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
#include <vector>
#include <tsclex/token.hpp>
#include "type_definition.hpp"

namespace tscc::parse::state {
class template_literal_type_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for template literal types (`` `a${T}b` ``)
 *
 * A template with no substitutions (`` `abc` ``) has an empty span list
 * — Microsoft models that case as a literal type over a
 * NoSubstitutionTemplateLiteral; TSCC keeps a single node shape.
 */
class template_literal_type_node final : public type_definition {
public:
	/**
	 * \brief One `${T}` substitution and the literal text following it
	 */
	struct span {
		/// The `${` token
		lex::token template_start;
		/// The substituted type
		std::unique_ptr<const type_definition> type;
		/// The `}` token
		lex::token template_end;
		/// The literal chunk after `}`, or an empty token if none
		lex::token literal;
	};

	explicit template_literal_type_node(lex::token start);

	type_definition::kind type_kind() const noexcept override {
		return kind::template_literal;
	}

	/**
	 * \brief Get the opening backtick token
	 */
	[[nodiscard]] const lex::token& start() const noexcept { return start_; }

	/**
	 * \brief Get the literal chunk before the first substitution
	 *
	 * An empty token when the template begins with `${`.
	 */
	[[nodiscard]] const lex::token& head() const noexcept { return head_; }

	/**
	 * \brief Get the substitution spans in source order
	 */
	[[nodiscard]] const std::vector<span>& spans() const noexcept {
		return spans_;
	}

	/**
	 * \brief Get the closing backtick token
	 */
	[[nodiscard]] const lex::token& end() const noexcept { return end_; }

private:
	friend class state::template_literal_type_state;

	lex::token start_;
	lex::token head_;
	std::vector<span> spans_;
	lex::token end_;
};

}  // namespace tscc::parse::ast
