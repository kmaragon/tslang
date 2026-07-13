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

#include "paren_or_arrow_state.hpp"
#include <tsclex/tokens/close_paren_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/eq_greater_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../ast/expression/binary_expression_node.hpp"
#include "../../ast/expression/call_expression_node.hpp"
#include "../../ast/expression/non_null_expression_node.hpp"
#include "../../ast/expression/conditional_expression_node.hpp"
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/expression/paren_expression_node.hpp"
#include "../../ast/type/type_context.hpp"
#include "../../ast/statement/statement_context.hpp"
#include "../../error/expected_token.hpp"
#include "../../error/expression_expected.hpp"
#include "../state_result.hpp"
#include "../statement/block_state.hpp"
#include "../token_helpers.hpp"
#include "../type/parameter_state.hpp"
#include "../type/return_type_state.hpp"
#include "assignment_expression_state.hpp"
#include "../../parser.hpp"
#include "binding_pattern_reread.hpp"
#include "conditional_expression_state.hpp"

using namespace tscc::parse::state;

paren_or_arrow_state::paren_or_arrow_state(lex::token open_paren,
										   ast::expression_context ctx)
	: ctx_(ctx), open_paren_(std::move(open_paren)) {}

paren_or_arrow_state::paren_or_arrow_state(lex::token open_paren,
										   ast::expression_context ctx,
										   lex::token async_keyword)
	: ctx_(ctx),
	  async_(std::move(async_keyword)),
	  open_paren_(std::move(open_paren)) {}

paren_or_arrow_state::paren_or_arrow_state(
	lex::token open_paren, ast::expression_context ctx, lex::token less_than,
	std::vector<std::unique_ptr<const ast::type_parameter_node>>
		type_parameters,
	lex::token greater_than)
	: ctx_(ctx),
	  type_params_less_(std::move(less_than)),
	  type_parameters_(std::move(type_parameters)),
	  type_params_greater_(std::move(greater_than)),
	  open_paren_(std::move(open_paren)) {}

state_result paren_or_arrow_state::process_content(parser& p,
													const lex::token& token) {
	if (speculating_return_type_ && p.speculation_failed()) {
		// The speculative arrow reading rolled back; the replayed `:`
		// closes the enclosing ternary instead. Undo the arrow scratch.
		p.clear_speculation_failure();
		speculating_return_type_ = false;
		committed_arrow_ = false;
		return_type_pushed_ = false;
		return_type_done_ = false;
		arrow_.reset();
		return finish_as_expression(token);
	}

	if (return_type_done_) {
		if (token.is<lex::tokens::eq_greater_token>()) {
			return begin_arrow(p, token);
		}
		throw expected_token(token.location(), "'=>'", token->to_string());
	}

	if (after_close_) {
		if (token.is<lex::tokens::eq_greater_token>()) {
			return begin_arrow(p, token);
		}
		if (token.is<lex::tokens::colon_token>()) {
			if (ctx_.in_conditional_true_branch && !committed_arrow_) {
				// `c ? (x): T => e` — Microsoft try-parses the arrow
				// (return type, `=>`) before conceding the ternary.
				p.begin_speculation();
				speculating_return_type_ = true;
			}
			committed_arrow_ = true;
			return_type_pushed_ = true;
			arrow_ = std::make_unique<ast::arrow_function_expression_node>();
			arrow_->colon_ = token;
			return state_result::push<return_type_state>(ast::type_context{});
		}
		return finish_as_expression(token);
	}

	if (pending_question_) {
		// `ident ?` — the next token picks optional parameter or ternary.
		lex::token name = std::move(captured_ident_);
		lex::token question = std::move(pending_question_);
		captured_ident_ = lex::token{};
		pending_question_ = lex::token{};
		if (token.is<lex::tokens::colon_token>() ||
			token.is<lex::tokens::comma_token>() ||
			token.is<lex::tokens::close_paren_token>()) {
			committed_arrow_ = true;
			return state_result::push<parameter_state>(
					   std::move(name), std::move(question),
					   ast::type_context{}, /*allow_initializer=*/true)
				.reprocess();
		}
		return state_result::push<conditional_expression_state>(
				   std::make_unique<ast::identifier_expression_node>(
					   std::move(name)),
				   std::move(question), ctx_.nested())
			.reprocess();
	}

	if (captured_ident_) {
		if (token.is<lex::tokens::question_token>()) {
			pending_question_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::colon_token>()) {
			committed_arrow_ = true;
			lex::token name = std::move(captured_ident_);
			captured_ident_ = lex::token{};
			return state_result::push<parameter_state>(
					   std::move(name), ast::type_context{},
					   /*allow_initializer=*/true)
				.reprocess();
		}
		if (token.is<lex::tokens::comma_token>() ||
			token.is<lex::tokens::close_paren_token>()) {
			// Still dual — record the bare identifier item.
			auto& it = items_.emplace_back();
			it.ident = std::move(captured_ident_);
			captured_ident_ = lex::token{};
			item_done_ = true;
			return state_result::stay().reprocess();
		}
		// An operator or call: this item is an expression.
		auto& tok = captured_ident_;
		auto seed = std::make_unique<ast::identifier_expression_node>(
			std::move(tok));
		captured_ident_ = lex::token{};
		return state_result::push<assignment_expression_state>(
				   std::move(seed), ctx_.nested())
			.reprocess();
	}

	if (item_done_) {
		if (token.is<lex::tokens::comma_token>()) {
			commas_.emplace_back(token);
			item_done_ = false;
			return state_result::stay();
		}
		if (token.is<lex::tokens::close_paren_token>()) {
			close_paren_ = token;
			after_close_ = true;
			return state_result::stay();
		}
		if (token.is<lex::tokens::colon_token>() && items_.back().expr &&
			!items_.back().spread_ellipsis) {
			// `({a}: ...` — a `:` after a literal item is never a valid
			// expression continuation, so it commits the arrow reading;
			// the literal re-reads as a destructured parameter.
			auto pattern = detail::binding_pattern_reread::from_expression(
				p, std::move(items_.back().expr));
			if (pattern) {
				items_.pop_back();
				item_done_ = false;
				committed_arrow_ = true;
				return state_result::push<parameter_state>(
						   std::move(pattern), ast::type_context{},
						   /*allow_initializer=*/true)
					.reprocess();
			}
		}
		throw expected_token(token.location(), "','", token->to_string());
	}

	// Item start.
	if (token.is<lex::tokens::close_paren_token>()) {
		if (items_.empty()) {
			// `()` can only begin an arrow.
			committed_arrow_ = true;
		} else {
			// `(a,)` — legal as an arrow head, TS1009 as an expression.
			trailing_comma_ = true;
		}
		close_paren_ = token;
		after_close_ = true;
		return state_result::stay();
	}
	if (token.is<lex::tokens::triple_dot_token>()) {
		if (async_) {
			// Dual under an async head: rest parameter vs spread
			// argument. Parse the expression; begin_arrow converts an
			// identifier spread back into a rest parameter.
			pending_spread_ = token;
			return state_result::push<assignment_expression_state>(
				ctx_.nested());
		}
		committed_arrow_ = true;
		return state_result::push<parameter_state>(ast::type_context{},
												   /*allow_initializer=*/true)
			.reprocess();
	}
	if (detail::can_be_identifier(token)) {
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		captured_ident_ = std::move(normalized);
		return state_result::stay();
	}
	// Any other expression start (literal, `{`, `[`, unary, nested
	// parens). `{`/`[` items stay dual: they parse as literals and
	// re-read as destructuring parameters if the arrow commits.
	return state_result::push<assignment_expression_state>(ctx_.nested())
		.reprocess();
}

state_result paren_or_arrow_state::finish_as_expression(
	const lex::token& token) {
	if (async_) {
		// `async(...)` — a call of a function named `async`.
		if (committed_arrow_) {
			throw expected_token(token.location(), "'=>'",
								 token->to_string());
		}
		std::vector<std::unique_ptr<const ast::expression_node>> args;
		args.reserve(items_.size());
		for (auto& it : items_) {
			std::unique_ptr<const ast::expression_node> piece;
			if (it.expr) {
				piece = std::move(it.expr);
			} else {
				piece = std::make_unique<ast::identifier_expression_node>(
					std::move(it.ident));
			}
			if (it.spread_ellipsis) {
				piece =
					std::make_unique<ast::spread_element_expression_node>(
						std::move(it.spread_ellipsis), std::move(piece));
			}
			args.emplace_back(std::move(piece));
		}
		lex::token callee = std::move(async_);
		detail::normalize_identifier(callee);
		return state_result::complete(
				   std::make_unique<ast::call_expression_node>(
					   std::make_unique<ast::identifier_expression_node>(
						   std::move(callee)),
					   lex::token{}, std::move(open_paren_), std::move(args),
					   std::move(close_paren_)))
			.reprocess();
	}
	if (items_.empty() || trailing_comma_) {
		// `()` and `(a,)` both report TS1109 at the `)` (verified
		// against tsc), even though both are legal arrow heads.
		throw expression_expected(close_paren_.location());
	}
	if (committed_arrow_) {
		throw expected_token(token.location(), "'=>'", token->to_string());
	}

	// Fold the items into a left-nested comma expression.
	std::unique_ptr<const ast::expression_node> expr;
	std::size_t comma_index = 0;
	for (auto& it : items_) {
		std::unique_ptr<const ast::expression_node> piece;
		if (it.expr) {
			piece = std::move(it.expr);
		} else {
			piece = std::make_unique<ast::identifier_expression_node>(
				std::move(it.ident));
		}
		if (!expr) {
			expr = std::move(piece);
		} else {
			expr = std::make_unique<ast::binary_expression_node>(
				std::move(expr), std::move(commas_[comma_index++]),
				std::move(piece));
		}
	}

	return state_result::complete(std::make_unique<ast::paren_expression_node>(
									  std::move(open_paren_), std::move(expr),
									  std::move(close_paren_)))
		.reprocess();
}

state_result paren_or_arrow_state::begin_arrow(parser& p,
											   const lex::token& arrow) {
	if (speculating_return_type_) {
		// The `=>` after the return type proves the arrow reading.
		p.commit_speculation();
		speculating_return_type_ = false;
	}
	if (!arrow_) {
		arrow_ = std::make_unique<ast::arrow_function_expression_node>();
	}
	arrow_->async_ = std::move(async_);
	arrow_->less_than_ = std::move(type_params_less_);
	arrow_->type_parameters_ = std::move(type_parameters_);
	arrow_->greater_than_ = std::move(type_params_greater_);
	arrow_->open_paren_ = std::move(open_paren_);
	arrow_->close_paren_ = std::move(close_paren_);
	arrow_->arrow_ = arrow;

	for (auto& it : items_) {
		if (it.param) {
			auto* raw = const_cast<ast::parameter_node*>(it.param.release());
			arrow_->parameters_.emplace_back(
				std::unique_ptr<const ast::parameter_node>(raw));
			continue;
		}
		if (it.ident) {
			auto param = std::make_unique<ast::parameter_node>();
			param->name_ = std::move(it.ident);
			arrow_->parameters_.emplace_back(std::move(param));
			continue;
		}

		auto param = std::make_unique<ast::parameter_node>();
		std::unique_ptr<const ast::expression_node> expr = std::move(it.expr);

		if (it.spread_ellipsis) {
			// `async (...args) =>` / `async (...[a]) =>` — the dual
			// spread re-reads as a rest parameter.
			param->ellipsis_ = std::move(it.spread_ellipsis);
		} else if (expr->expression_kind() ==
				   ast::expression_node::kind::assignment) {
			// `(a = 1) =>` / `({a} = {}) =>` — re-read the cover
			// assignment as a defaulted parameter.
			auto* assign = const_cast<ast::assignment_expression_node*>(
				static_cast<const ast::assignment_expression_node*>(
					expr.get()));
			if (assign->op_.is<lex::tokens::eq_token>()) {
				param->eq_ = std::move(assign->op_);
				param->initializer_ = param->adopt_child(
					std::unique_ptr<ast::expression_node>(
						const_cast<ast::expression_node*>(
							assign->value_.release())));
				auto target = std::move(assign->target_);
				expr = std::move(target);
			}
		}

		if (expr->expression_kind() ==
			ast::expression_node::kind::identifier) {
			param->name_ =
				static_cast<const ast::identifier_expression_node*>(
					expr.get())
					->name();
			arrow_->parameters_.emplace_back(std::move(param));
			continue;
		}
		auto pattern = detail::binding_pattern_reread::from_expression(
			p, std::move(expr));
		if (!pattern) {
			// Not a parameter under any reading — Microsoft ends the
			// expression statement before the arrow (verified: TS1005
			// "';' expected" at the `=>`).
			throw expected_token(arrow.location(), "';'",
								 arrow->to_string());
		}
		param->pattern_ = param->adopt_child(
			std::unique_ptr<ast::binding_pattern>(pattern.release()));
		arrow_->parameters_.emplace_back(std::move(param));
	}

	body_pushed_ = true;
	return state_result::push<arrow_body_state>(ctx_.nested());
}

accept_result paren_or_arrow_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (body_pushed_) {
		arrow_->body_ = std::move(child);
		return accept_result::complete(std::move(arrow_));
	}

	if (return_type_pushed_ && !return_type_done_) {
		arrow_->return_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return_type_done_ = true;
		return accept_result::stay();
	}

	if (child->node_kind() == ast::ast_node::kind::parameter) {
		auto& it = items_.emplace_back();
		it.param = std::unique_ptr<const ast::parameter_node>(
			static_cast<const ast::parameter_node*>(child.release()));
		item_done_ = true;
		return accept_result::stay();
	}

	auto& it = items_.emplace_back();
	it.expr = std::unique_ptr<const ast::expression_node>(
		static_cast<const ast::expression_node*>(child.release()));
	it.spread_ellipsis = std::move(pending_spread_);
	pending_spread_ = lex::token{};
	item_done_ = true;
	return accept_result::stay();
}

arrow_body_state::arrow_body_state(ast::expression_context ctx) : ctx_(ctx) {}

state_result arrow_body_state::process(parser& /*p*/,
									   const lex::token& token) {
	if (token.is<lex::tokens::open_brace_token>()) {
		ast::statement_context body_ctx;
		body_ctx.allow_return = true;
		return state_result::push<block_state>(token, body_ctx);
	}
	return state_result::push<assignment_expression_state>(ctx_).reprocess();
}

accept_result arrow_body_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}
