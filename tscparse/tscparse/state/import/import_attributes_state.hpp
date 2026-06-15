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

#include <optional>
#include <vector>
#include "../../ast/import_node.hpp"
#include "../parser_state.hpp"

namespace tscc::parse::state {

/**
 * \brief Parser sub-state for the contents of an import attributes clause
 *
 * Entered after the parent consumes the attributes keyword (with/assert
 * on import statements, `with:`/`assert:` on import types). Handles the
 * open brace, key: value pairs, commas, and close brace, appending each
 * entry to the supplied vector.
 *
 * Completes with nullptr since no separate AST node is produced.
 */
class import_attributes_state : public parser_state {
public:
	explicit import_attributes_state(std::vector<ast::import_attribute>* into);

	state_result process(parser& p, const lex::token& token) override;
	accept_result accept_child(std::unique_ptr<ast::ast_node> child) override;

private:
	enum class phase {
		expect_open_brace,
		expect_key_or_close,
		after_key,
		after_colon,
		after_value,
	};

	std::vector<ast::import_attribute>* into_;
	phase phase_ = phase::expect_open_brace;

	std::optional<lex::token> pending_key_;

	class expect_open_brace_visitor;
	class expect_key_or_close_visitor;
	class after_key_visitor;
	class after_colon_visitor;
	class after_value_visitor;
};

}  // namespace tscc::parse::state
