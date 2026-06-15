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

#include "type_query_state.hpp"
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "import_type_state.hpp"
#include "type_argument_list_state.hpp"

using namespace tscc::parse::state;

type_query_state::type_query_state(const lex::token& typeof_keyword,
								   ast::type_context ctx)
	: ctx_(ctx),
	  node_(std::make_unique<ast::type_query_node>(typeof_keyword)) {}

state_result type_query_state::process_content(parser& /*p*/,
											   const lex::token& token) {
	if (expect_segment_) {
		if (node_->expr_name_.empty() &&
			token.is<lex::tokens::import_token>()) {
			// `typeof import("mod")` — the typeof keyword transfers onto
			// the import_type_node; this state just forwards the result.
			import_path_ = true;
			return state_result::push<import_type_state>(
				node_->typeof_keyword_, token, ctx_);
		}
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "identifier",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->expr_name_.segments_.emplace_back(std::move(normalized));
		expect_segment_ = false;
		return state_result::stay();
	}

	if (!type_args_done_) {
		if (token.is<lex::tokens::dot_token>()) {
			expect_segment_ = true;
			return state_result::stay();
		}

		if (token.is<lex::tokens::less_token>()) {
			type_args_done_ = true;
			node_->less_than_ = token;
			return state_result::push<type_argument_list_state>(
				&node_->type_arguments_, &node_->greater_than_, ctx_);
		}
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result type_query_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (import_path_) {
		return accept_result::complete(std::move(child));
	}
	// type_argument_list_state completes with nullptr after populating
	// the node's type arguments directly.
	return accept_result::complete(std::move(node_));
}

std::optional<state_result> type_query_state::on_eof() {
	// Complete unless mid-name (`typeof` or `typeof A.` with no
	// following segment).
	if (!expect_segment_ && !node_->expr_name_.empty()) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}
