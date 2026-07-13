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
class jsx_element_state;
}

namespace tscc::parse::ast {

class jsx_element_expression_node;

/**
 * \brief One attribute of a JSX element
 *
 * The forms are distinguished by which fields are set:
 * - flag: name only (`<input disabled>`)
 * - string value: name + value (`type="text"`)
 * - expression value: name + value_open + expression + value_close
 *   (`on={handler}`)
 * - spread: ellipsis + expression, no name (`{...props}`)
 */
struct jsx_attribute {
	/// The attribute name; empty for a spread attribute
	lex::token name;
	/// The quoted string value (`="text"`), or empty
	lex::token value;
	/// The `{` opening an expression value or spread
	lex::token value_open;
	/// The `...` of a spread attribute
	lex::token ellipsis;
	/// The value or spread expression, or null
	std::unique_ptr<const expression_node> expression;
	/// The `}` closing an expression value or spread
	lex::token value_close;
};

/**
 * \brief One child of a JSX element
 *
 * The forms are distinguished by which fields are set:
 * - text: the text token (entity references decoded by the lexer)
 * - expression container: expression_open [+ expression] +
 *   expression_close — `{}` is a legal empty container
 * - nested element or fragment: element
 */
struct jsx_child {
	/// The text run, or empty
	lex::token text;
	/// The `{` of an expression container
	lex::token expression_open;
	/// The contained expression; null for `{}`
	std::unique_ptr<const expression_node> expression;
	/// The `}` of an expression container
	lex::token expression_close;
	/// A nested element/fragment, or null
	std::unique_ptr<const jsx_element_expression_node> element;
};

/**
 * \brief AST node for JSX elements and fragments (.tsx sources)
 *
 * `<div a="1" {...rest}>children</div>`, `<input />`, and fragments
 * (`<>...</>` — is_fragment(), empty tag name). The lexer guarantees
 * tag pairing (TS17008/TS17015), so close_token() always matches.
 */
class jsx_element_expression_node final : public expression_node {
public:
	explicit jsx_element_expression_node(lex::token start);

	expression_node::kind expression_kind() const noexcept override {
		return kind::jsx_element;
	}

	/**
	 * \brief Whether this is a fragment (`<>...</>`)
	 */
	[[nodiscard]] bool is_fragment() const noexcept;

	/**
	 * \brief Whether the element self-closes (`<input />`)
	 */
	[[nodiscard]] bool is_self_closing() const noexcept {
		return static_cast<bool>(self_closing_);
	}

	/**
	 * \brief Get the opening tag token (carries the element name)
	 */
	[[nodiscard]] const lex::token& start_token() const noexcept {
		return start_;
	}

	/**
	 * \brief Get the attributes in source order
	 */
	[[nodiscard]] const std::vector<jsx_attribute>& attributes()
		const noexcept {
		return attributes_;
	}

	/**
	 * \brief Get the children in source order (empty when self-closing)
	 */
	[[nodiscard]] const std::vector<jsx_child>& children() const noexcept {
		return children_;
	}

	/**
	 * \brief Get the closing tag token; empty when self-closing
	 */
	[[nodiscard]] const lex::token& close_token() const noexcept {
		return close_;
	}

private:
	friend class state::jsx_element_state;

	lex::token start_;
	std::vector<jsx_attribute> attributes_;
	lex::token self_closing_;
	lex::token end_;
	std::vector<jsx_child> children_;
	lex::token close_;
};

}  // namespace tscc::parse::ast
