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
#include <vector>
#include <tsclex/token.hpp>
#include "ast_node.hpp"
#include "expression/expression_node.hpp"
#include "property_name.hpp"

namespace tscc::parse::state {
class binding_pattern_state;
class paren_or_arrow_state;
namespace detail {
struct binding_pattern_reread;
}
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

class binding_pattern;

/**
 * \brief The target of one binding: an identifier or a nested pattern
 *
 * Check is_identifier() first; identifier() is meaningful only then,
 * and pattern() returns nullptr for the identifier form — the same
 * decode idiom as property_name.
 */
class binding_target {
public:
	/**
	 * \brief Bind a plain identifier
	 */
	explicit binding_target(lex::token identifier);

	/**
	 * \brief Bind a nested pattern (`{ a: [x, y] }`)
	 */
	explicit binding_target(std::unique_ptr<const binding_pattern> pattern);

	binding_target(binding_target&&) noexcept = default;
	binding_target& operator=(binding_target&&) noexcept = default;

	/**
	 * \brief Whether the target is a plain identifier
	 */
	[[nodiscard]] bool is_identifier() const noexcept {
		return pattern_ == nullptr;
	}

	/**
	 * \brief Get the identifier token (valid only when is_identifier())
	 */
	[[nodiscard]] const lex::token& identifier() const noexcept {
		return identifier_;
	}

	/**
	 * \brief Get the nested pattern, or nullptr for the identifier form
	 */
	[[nodiscard]] const binding_pattern* pattern() const noexcept {
		return pattern_.get();
	}

private:
	lex::token identifier_;
	std::unique_ptr<const binding_pattern> pattern_;
};

/**
 * \brief One element of a binding pattern
 *
 * Object patterns: `a`, `a = init`, `name: target`, `[computed]:
 * target`, `...rest`. Array patterns: `target`, `target = init`,
 * `...rest`, and holes (target disengaged).
 */
struct binding_element {
	/// The `...` of a rest element
	lex::token ellipsis;
	/// The property name; engaged only for the renamed object form
	/// (`name: target`). Shorthands put the identifier in target.
	std::optional<property_name> name;
	/// The `:` before a renamed target (object patterns)
	lex::token colon;
	/// The bound target; disengaged for an array hole
	std::optional<binding_target> target;
	/// The `=` before the default
	lex::token eq;
	/// The default value, or null
	std::unique_ptr<const expression_node> initializer;
};

/**
 * \brief AST node for destructuring binding patterns
 *
 * `{ a, b: { c }, ...rest }` and `[x, , y = 1, ...zs]` as they appear
 * in variable declarations, parameters, and catch bindings.
 * Destructuring *assignment* targets (`[a, b] = pair`) stay
 * expressions, mirroring Microsoft.
 */
class binding_pattern final : public ast_node {
public:
	/**
	 * \brief Discriminant for the two pattern shapes
	 */
	enum class kind : uint8_t { object, array };

	binding_pattern(kind pattern_kind, lex::token open);

	ast_node::kind node_kind() const noexcept override {
		return ast_node::kind::binding_pattern_kind;
	}

	/**
	 * \brief Get the pattern shape
	 */
	[[nodiscard]] binding_pattern::kind pattern_kind() const noexcept {
		return kind_;
	}

	/**
	 * \brief Get the elements in source order
	 */
	[[nodiscard]] const std::vector<binding_element>& elements()
		const noexcept {
		return elements_;
	}

	/**
	 * \brief Get the opening `{` or `[` token
	 */
	[[nodiscard]] const lex::token& open_token() const noexcept {
		return open_;
	}

	/**
	 * \brief Get the closing `}` or `]` token
	 */
	[[nodiscard]] const lex::token& close_token() const noexcept {
		return close_;
	}

private:
	friend class state::binding_pattern_state;
	friend class state::paren_or_arrow_state;
	friend struct state::detail::binding_pattern_reread;

	binding_pattern::kind kind_;
	lex::token open_;
	std::vector<binding_element> elements_;
	lex::token close_;
};

}  // namespace tscc::parse::ast
