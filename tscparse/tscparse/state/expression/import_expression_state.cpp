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

#include "import_expression_state.hpp"
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include "../../ast/expression/yield_expression_node.hpp"
#include "../../error/expression_expected.hpp"
#include "../../error/invalid_meta_property.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "lhs_expression_state.hpp"

using namespace tscc::parse::state;

import_expression_state::import_expression_state(lex::token import_keyword,
												 ast::expression_context ctx)
	: import_(std::move(import_keyword)), ctx_(ctx) {}

state_result import_expression_state::process(parser& /*p*/,
											  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (expecting_meta_name_) {
		if (detail::can_be_identifier(token) &&
			token->to_string() == "meta") {
			return state_result::complete(
				std::make_unique<ast::meta_property_node>(
					std::move(import_), std::move(dot_), token));
		}
		throw invalid_meta_property(token.location(), token->to_string(),
									"import", "meta");
	}

	if (token.is<lex::tokens::open_paren_token>() && !args_pushed_) {
		open_paren_ = token;
		args_pushed_ = true;
		return state_result::push<arguments_state>(&arguments_, &close_paren_,
												   ctx_.nested());
	}
	if (token.is<lex::tokens::dot_token>() && !args_pushed_) {
		dot_ = token;
		expecting_meta_name_ = true;
		return state_result::stay();
	}

	throw expression_expected(import_.location());
}

accept_result import_expression_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	// arguments_state writes through the member pointers and completes
	// with nullptr.
	return accept_result::complete(
		std::make_unique<ast::import_call_expression_node>(
			std::move(import_), std::move(open_paren_), std::move(arguments_),
			std::move(close_paren_)));
}
