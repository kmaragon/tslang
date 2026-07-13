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
#include "expression_node.hpp"

namespace tscc::parse::state {
class template_literal_expression_state;
}

namespace tscc::parse::ast {

/**
 * \brief AST node for template literal expressions (`` `a${x}b` ``)
 *
 * A template with no substitutions has an empty span list.
 */
class template_literal_expression_node final : public expression_node {
public:
	/**
	 * \brief One `${x}` substitution and the literal text following it
	 */
	struct span {
		/// The `${` token
		lex::token template_start;
		/// The substituted expression
		std::unique_ptr<const expression_node> expression;
		/// The `}` token
		lex::token template_end;
		/// The literal chunk after `}`, or an empty token if none
		lex::token literal;
	};

	explicit template_literal_expression_node(lex::token start);

	expression_node::kind expression_kind() const noexcept override {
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
	friend class state::template_literal_expression_state;

	lex::token start_;
	lex::token head_;
	std::vector<span> spans_;
	lex::token end_;
};

/**
 * \brief AST node for tagged templates (``tag`a${x}` ``)
 */
class tagged_template_expression_node final : public expression_node {
public:
	tagged_template_expression_node(
		std::unique_ptr<const expression_node> tag,
		std::unique_ptr<const template_literal_expression_node> literal);

	expression_node::kind expression_kind() const noexcept override {
		return kind::tagged_template;
	}

	/**
	 * \brief Get the tag expression
	 */
	[[nodiscard]] const expression_node& tag() const noexcept { return *tag_; }

	/**
	 * \brief Get the template literal
	 */
	[[nodiscard]] const template_literal_expression_node& literal()
		const noexcept {
		return *literal_;
	}

private:
	std::unique_ptr<const expression_node> tag_;
	std::unique_ptr<const template_literal_expression_node> literal_;
};

}  // namespace tscc::parse::ast
