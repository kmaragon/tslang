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
#include "../ast/binding_pattern.hpp"
#include "parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parses a destructuring binding pattern after its `{` or `[`
 *
 * The opening token picks the shape. Object patterns admit shorthands
 * (`{ a, b = 1 }`), renames (`{ a: c, "s": d, [k]: e }`), and an
 * identifier rest (`{ ...r }`). Array patterns admit holes (`[, x]`),
 * nested targets (`[{ a }, [b]]`), defaults, and a rest whose target
 * may itself be a pattern (`[...[x, y]]`).
 *
 * Grammar errors are reported at parse time with Microsoft's codes:
 * TS1180/TS1181 for a malformed element, TS1186 for a rest default,
 * TS1013 for a trailing comma after the rest, and TS2462 (at the rest
 * target) when the rest is not last.
 */
class binding_pattern_state : public parser_state {
public:
	explicit binding_pattern_state(const lex::token& open);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	[[nodiscard]] bool is_object() const noexcept {
		return node_->pattern_kind() == ast::binding_pattern::kind::object;
	}
	void finish_target(ast::binding_target target,
					   const lex::source_location& location);

	std::unique_ptr<ast::binding_pattern> node_;
	/// An element is complete; only `,` or the close may follow.
	bool filled_ = false;
	/// The back element has its target; a `=` default may follow.
	bool element_tail_ = false;
	/// After `name:` or `...` — the next token begins the target.
	bool expecting_target_ = false;
	std::optional<ast::property_name> pending_name_;
	lex::token pending_ellipsis_;
	lex::token pending_colon_;
	// Computed-name scratch (`[expr]:` in object patterns).
	lex::token open_bracket_;
	std::unique_ptr<const ast::expression_node> computed_name_expression_;
	bool computed_expression_pushed_ = false;
	bool nested_pushed_ = false;
	bool initializer_pushed_ = false;
	// Where the rest target began — TS2462 points here.
	std::optional<lex::source_location> rest_location_;
	// A comma followed the rest element: TS1013 if the pattern closes,
	// TS2462 if anything else follows.
	std::optional<lex::source_location> after_rest_comma_;
};

}  // namespace tscc::parse::state
