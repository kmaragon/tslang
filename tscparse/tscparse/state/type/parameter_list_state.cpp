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

#include "parameter_list_state.hpp"
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "parameter_state.hpp"

using namespace tscc::parse::state;

parameter_list_state::parameter_list_state(
	std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
	lex::token* close_paren, ast::type_context ctx, bool allow_initializers)
	: parameters_(parameters),
	  close_paren_(close_paren),
	  ctx_(ctx),
	  allow_initializers_(allow_initializers) {}

parameter_list_state::parameter_list_state(
	std::vector<std::unique_ptr<const ast::parameter_node>>* parameters,
	lex::token* close_paren, lex::token first_name, ast::type_context ctx)
	: parameters_(parameters),
	  close_paren_(close_paren),
	  ctx_(ctx),
	  first_name_(std::move(first_name)) {}

state_result parameter_list_state::process(parser& /*p*/,
										   const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::close_paren_token>()) {
		*close_paren_ = token;
		return state_result::complete(nullptr);
	}

	if (!init_done_) {
		init_done_ = true;
		if (first_name_) {
			return state_result::push<parameter_state>(std::move(first_name_),
													   ctx_,
													   allow_initializers_)
				.reprocess();
		}
		return state_result::push<parameter_state>(ctx_, allow_initializers_)
			.reprocess();
	}

	if (token.is<lex::tokens::comma_token>()) {
		if (!need_separator_) {
			throw expected_token(token.location(), "parameter",
								 token->to_string());
		}
		need_separator_ = false;
		return state_result::stay();
	}

	if (need_separator_) {
		throw expected_token(token.location(), "',' or ')'",
							 token->to_string());
	}

	return state_result::push<parameter_state>(ctx_, allow_initializers_)
		.reprocess();
}

accept_result parameter_list_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	parameters_->emplace_back(std::unique_ptr<const ast::parameter_node>(
		static_cast<const ast::parameter_node*>(child.release())));
	need_separator_ = true;
	return accept_result::stay();
}
