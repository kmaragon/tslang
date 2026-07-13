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

#include "decorated_class_state.hpp"
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/export_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include "../ast/class_node.hpp"
#include "../ast/export_default_node.hpp"
#include "../error/decorators_are_not_valid_here.hpp"
#include "class_state.hpp"
#include "export_state.hpp"
#include "expression/lhs_expression_state.hpp"
#include "state_result.hpp"

using namespace tscc::parse::state;

decorated_class_state::decorated_class_state(const lex::token& at,
											 bool allow_export,
											 bool allow_anonymous)
	: first_at_(at),
	  pending_at_(at),
	  allow_export_(allow_export),
	  allow_anonymous_(allow_anonymous) {}

state_result decorated_class_state::process(parser& /*p*/,
											const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (pending_at_ && !expression_pushed_) {
		expression_pushed_ = true;
		return state_result::push<lhs_expression_state>().reprocess();
	}

	if (token.is<lex::tokens::at_token>()) {
		pending_at_ = token;
		expression_pushed_ = true;
		return state_result::push<lhs_expression_state>();
	}

	if (token.is<lex::tokens::class_token>()) {
		target_pushed_ = true;
		return state_result::push<class_state>(token, allow_anonymous_);
	}
	if (token.is<lex::tokens::abstract_token>()) {
		target_pushed_ = true;
		return state_result::push<abstract_class_dispatch_state>(token);
	}
	if (allow_export_ && token.is<lex::tokens::export_token>()) {
		target_pushed_ = true;
		return state_result::push<export_state>(token, /*module_like=*/true);
	}

	throw decorators_are_not_valid_here(first_at_.location());
}

accept_result decorated_class_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (expression_pushed_ && !target_pushed_) {
		auto& entry = decorators_.emplace_back();
		entry.at = std::move(pending_at_);
		entry.expression = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		pending_at_ = lex::token{};
		expression_pushed_ = false;
		return accept_result::stay();
	}

	ast::class_node* node = nullptr;
	if (child->node_kind() == ast::ast_node::kind::class_kind) {
		node = static_cast<ast::class_node*>(child.get());
	} else if (child->node_kind() ==
			   ast::ast_node::kind::export_default) {
		// `@dec export default class` — the class rides inside.
		auto& def = static_cast<ast::export_default_node&>(*child);
		if (def.declaration() &&
			def.declaration()->node_kind() ==
				ast::ast_node::kind::class_kind) {
			node = const_cast<ast::class_node*>(
				static_cast<const ast::class_node*>(def.declaration()));
		}
	}
	if (!node) {
		// `@dec export const x` and friends — only classes take
		// decorators.
		throw decorators_are_not_valid_here(first_at_.location());
	}
	node->decorators_ = std::move(decorators_);
	// Decorator expressions become children of the class they decorate.
	for (auto& entry : node->decorators_) {
		std::unique_ptr<ast::ast_node> handle(
			const_cast<ast::expression_node*>(entry.expression.get()));
		handle = node->adopt_child(std::move(handle));
		handle.release();
	}
	return accept_result::complete(std::move(child));
}
