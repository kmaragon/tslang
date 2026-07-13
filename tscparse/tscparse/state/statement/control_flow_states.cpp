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

#include "control_flow_states.hpp"
#include <tsclex/tokens/await_token.hpp>
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/else_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/of_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/using_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include <tsclex/tokens/while_token.hpp>
#include "../../ast/statement/variable_statement_node.hpp"
#include "../../error/expected_token.hpp"
#include "../expression/expression_state.hpp"
#include "../state_result.hpp"
#include "block_state.hpp"
#include "variable_statement_state.hpp"

using namespace tscc::parse::state;

if_statement_state::if_statement_state(lex::token if_keyword,
									   ast::statement_context ctx)
	: node_(std::make_unique<ast::if_statement_node>(std::move(if_keyword))),
	  ctx_(ctx) {}

state_result if_statement_state::process(parser& /*p*/,
										 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!node_->open_paren_) {
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			return state_result::push<expression_state>();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (condition_done_ && !node_->close_paren_) {
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->close_paren_ = token;
			return state_result::push<statement_body_state>(ctx_);
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	if (then_done_ && !else_seen_) {
		if (token.is<lex::tokens::else_token>()) {
			node_->else_keyword_ = token;
			else_seen_ = true;
			return state_result::push<statement_body_state>(ctx_);
		}
		return state_result::complete(std::move(node_)).reprocess();
	}

	throw expected_token(token.location(), "statement", token->to_string());
}

accept_result if_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!condition_done_) {
		node_->condition_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		condition_done_ = true;
		return accept_result::stay();
	}
	auto stmt = std::unique_ptr<const ast::statement_node>(
		static_cast<const ast::statement_node*>(child.release()));
	if (!then_done_) {
		node_->then_ = std::move(stmt);
		then_done_ = true;
		return accept_result::stay();
	}
	node_->else_ = std::move(stmt);
	return accept_result::complete(std::move(node_));
}

std::optional<state_result> if_statement_state::on_eof() {
	if (then_done_ && !else_seen_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

while_statement_state::while_statement_state(lex::token while_keyword,
											 ast::statement_context ctx)
	: node_(std::make_unique<ast::while_statement_node>(
		  std::move(while_keyword))),
	  ctx_(ctx) {}

state_result while_statement_state::process(parser& /*p*/,
											const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!node_->open_paren_) {
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			return state_result::push<expression_state>();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (condition_done_ && !node_->close_paren_) {
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->close_paren_ = token;
			return state_result::push<statement_body_state>(ctx_.loop_body());
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	throw expected_token(token.location(), "statement", token->to_string());
}

accept_result while_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!condition_done_) {
		node_->condition_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		condition_done_ = true;
		return accept_result::stay();
	}
	node_->body_ = std::unique_ptr<const ast::statement_node>(
		static_cast<const ast::statement_node*>(child.release()));
	return accept_result::complete(std::move(node_));
}

do_statement_state::do_statement_state(lex::token do_keyword,
									   ast::statement_context ctx)
	: node_(std::make_unique<ast::do_statement_node>(std::move(do_keyword))),
	  ctx_(ctx) {}

state_result do_statement_state::process(parser& /*p*/,
										 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!body_done_) {
		return state_result::push<statement_body_state>(ctx_.loop_body())
			.reprocess();
	}

	if (!while_seen_) {
		if (token.is<lex::tokens::while_token>()) {
			node_->while_ = token;
			while_seen_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'while'", token->to_string());
	}

	if (!node_->open_paren_) {
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			return state_result::push<expression_state>();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (condition_done_ && !close_seen_) {
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->close_paren_ = token;
			close_seen_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	// The semicolon after do-while is always insertable.
	if (token.is<lex::tokens::semicolon_token>()) {
		node_->semicolon_ = token;
		return state_result::complete(std::move(node_));
	}
	return state_result::complete(std::move(node_)).reprocess();
}

accept_result do_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (!body_done_) {
		node_->body_ = std::unique_ptr<const ast::statement_node>(
			static_cast<const ast::statement_node*>(child.release()));
		body_done_ = true;
		return accept_result::stay();
	}
	node_->condition_ = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	condition_done_ = true;
	return accept_result::stay();
}

std::optional<state_result> do_statement_state::on_eof() {
	if (close_seen_) {
		return state_result::complete(std::move(node_));
	}
	return std::nullopt;
}

for_statement_state::for_statement_state(lex::token for_keyword,
										 ast::statement_context ctx)
	: node_(std::make_unique<ast::for_statement_node>(std::move(for_keyword))),
	  ctx_(ctx) {}

state_result for_statement_state::process(parser& /*p*/,
										  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!open_seen_) {
		if (token.is<lex::tokens::await_token>() && !node_->await_) {
			// `for await (... of ...)`; async-context validity is a
			// later pass's concern.
			node_->await_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			open_seen_ = true;
			return state_result::stay();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (!init_done_) {
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->first_semicolon_ = token;
			init_done_ = true;
			head_done_ = true;  // classic form committed, no init
			return state_result::stay();
		}
		if (token.is<lex::tokens::var_token>() ||
			token.is<lex::tokens::let_token>() ||
			token.is<lex::tokens::const_token>() ||
			token.is<lex::tokens::using_token>()) {
			return state_result::push<variable_statement_state>(
				token, ctx_, variable_statement_state::mode::for_init);
		}
		ast::expression_context init_ctx;
		init_ctx.allows_in = false;
		return state_result::push<expression_state>(init_ctx).reprocess();
	}

	if (init_done_ && !head_done_) {
		// The token after the init clause picks the form.
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->first_semicolon_ = token;
			head_done_ = true;
			return state_result::stay();
		}
		if (token.is<lex::tokens::in_token>()) {
			node_->kind_ = ast::statement_node::kind::for_in_statement;
			node_->in_of_ = token;
			head_done_ = true;
			return state_result::push<expression_state>();
		}
		if (token.is<lex::tokens::of_token>()) {
			node_->kind_ = ast::statement_node::kind::for_of_statement;
			node_->in_of_ = token;
			head_done_ = true;
			// The of-source is an assignment expression, not a comma
			// sequence.
			return state_result::push<expression_state>();
		}
		throw expected_token(token.location(), "';', 'in' or 'of'",
							 token->to_string());
	}

	if (node_->kind_ == ast::statement_node::kind::for_statement) {
		if (!condition_done_) {
			if (token.is<lex::tokens::semicolon_token>()) {
				node_->second_semicolon_ = token;
				condition_done_ = true;
				return state_result::stay();
			}
			if (node_->condition_) {
				throw expected_token(token.location(), "';'",
									 token->to_string());
			}
			return state_result::push<expression_state>().reprocess();
		}
		if (!update_done_) {
			if (token.is<lex::tokens::close_paren_token>()) {
				node_->close_paren_ = token;
				update_done_ = true;
				body_pushed_ = true;
				return state_result::push<statement_body_state>(
					ctx_.loop_body());
			}
			if (node_->update_) {
				throw expected_token(token.location(), "')'",
									 token->to_string());
			}
			return state_result::push<expression_state>().reprocess();
		}
	} else if (source_done_ && !node_->close_paren_) {
		if (token.is<lex::tokens::close_paren_token>()) {
			node_->close_paren_ = token;
			body_pushed_ = true;
			return state_result::push<statement_body_state>(ctx_.loop_body());
		}
		throw expected_token(token.location(), "')'", token->to_string());
	}

	throw expected_token(token.location(), "statement", token->to_string());
}

accept_result for_statement_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (body_pushed_) {
		node_->body_ = std::unique_ptr<const ast::statement_node>(
			static_cast<const ast::statement_node*>(child.release()));
		return accept_result::complete(std::move(node_));
	}

	if (!init_done_) {
		child = node_->adopt_child(std::move(child));
		node_->initializer_ = std::move(child);
		init_done_ = true;
		return accept_result::stay();
	}

	if (node_->kind_ != ast::statement_node::kind::for_statement) {
		node_->source_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		source_done_ = true;
		return accept_result::stay();
	}

	if (!condition_done_) {
		// The condition's terminating `;` arrives via reprocess.
		node_->condition_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}

	node_->update_ = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	return accept_result::stay();
}
