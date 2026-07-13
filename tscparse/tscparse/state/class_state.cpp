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

#include "class_state.hpp"
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/accessor_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/close_brace_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/constructor_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/exclamation_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/get_token.hpp>
#include <tsclex/tokens/implements_token.hpp>
#include <tsclex/tokens/less_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/open_paren_token.hpp>
#include <tsclex/tokens/override_token.hpp>
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/protected_token.hpp>
#include <tsclex/tokens/public_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/semicolon_token.hpp>
#include <tsclex/tokens/set_token.hpp>
#include <tsclex/tokens/static_token.hpp>
#include "../ast/statement/statement_context.hpp"
#include "../error/ambient_context_errors.hpp"
#include "../error/decorators_are_not_valid_here.hpp"
#include "../error/expected_token.hpp"
#include "../error/identifier_expected.hpp"
#include "../error/property_or_signature_expected.hpp"
#include "../parser.hpp"
#include "../ast/expression/identifier_expression_node.hpp"
#include "expression/assignment_expression_state.hpp"
#include "expression/lhs_expression_state.hpp"
#include "state_result.hpp"
#include "statement/block_state.hpp"
#include "token_helpers.hpp"
#include "type/parameter_list_state.hpp"
#include "type/return_type_state.hpp"
#include "type/type_argument_list_state.hpp"
#include "type/type_expression_state.hpp"
#include "type/type_index_signature_state.hpp"
#include "type/type_parameter_list_state.hpp"
#include "type/type_reference_state.hpp"

using namespace tscc::parse::state;

namespace {

bool is_member_modifier(const tscc::lex::token& token) {
	using namespace tscc::lex::tokens;
	return token.is<public_token>() || token.is<private_token>() ||
		   token.is<protected_token>() || token.is<static_token>() ||
		   token.is<readonly_token>() || token.is<abstract_token>() ||
		   token.is<override_token>() || token.is<declare_token>() ||
		   token.is<accessor_token>() || token.is<async_token>();
}

bool is_member_continuation(const tscc::lex::token& token) {
	using namespace tscc::lex::tokens;
	return token.is<open_paren_token>() || token.is<less_token>() ||
		   token.is<colon_token>() || token.is<semicolon_token>() ||
		   token.is<eq_token>() || token.is<question_token>() ||
		   token.is<exclamation_token>() || token.is<close_brace_token>() ||
		   token.is<newline_token>();
}

}  // namespace

class_state::class_state(lex::token class_keyword, bool allow_anonymous,
						 bool ambient)
	: node_(std::make_unique<ast::class_node>(std::move(class_keyword))),
	  allow_anonymous_(allow_anonymous),
	  ambient_(ambient) {}

class_state::class_state(lex::token abstract_keyword, lex::token class_keyword,
						 bool ambient)
	: node_(std::make_unique<ast::class_node>(std::move(class_keyword))),
	  ambient_(ambient) {
	node_->abstract_ = std::move(abstract_keyword);
}

state_result class_state::process(parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (body_open_) {
		if (token.is<lex::tokens::close_brace_token>()) {
			node_->close_brace_ = token;
			return state_result::complete(std::move(node_));
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			return state_result::stay();
		}
		return state_result::push<class_member_state>(ambient_).reprocess();
	}

	if (!name_done_) {
		if (detail::can_be_identifier(token)) {
			lex::token name = token;
			detail::normalize_identifier(name);
			node_->name_ = std::move(name);
			name_done_ = true;
			return state_result::stay();
		}
		if (allow_anonymous_) {
			name_done_ = true;
			return state_result::stay().reprocess();
		}
		throw identifier_expected(token.location());
	}

	if (token.is<lex::tokens::less_token>() && !type_params_pushed_ &&
		!extends_pushed_) {
		node_->less_than_ = token;
		type_params_pushed_ = true;
		return state_result::push<type_parameter_list_state>(
			&node_->type_parameters_, &node_->greater_than_);
	}

	if (token.is<lex::tokens::extends_token>() && !extends_pushed_) {
		node_->extends_keyword_ = token;
		extends_pushed_ = true;
		// The heritage is a value expression (any constructable).
		return state_result::push<lhs_expression_state>();
	}

	if (extends_done_ && token.is<lex::tokens::less_token>() &&
		!extends_args_pushed_) {
		node_->extends_less_than_ = token;
		extends_args_pushed_ = true;
		return state_result::push<type_argument_list_state>(
			&node_->extends_type_arguments_, &node_->extends_greater_than_,
			ast::type_context{});
	}

	if (token.is<lex::tokens::implements_token>() &&
		!node_->implements_keyword_) {
		node_->implements_keyword_ = token;
		implements_entry_pending_ = true;
		return state_result::push<type_reference_state>(ast::type_context{});
	}

	if (token.is<lex::tokens::comma_token>() && implements_entry_pending_) {
		return state_result::push<type_reference_state>(ast::type_context{});
	}

	if (token.is<lex::tokens::open_brace_token>()) {
		node_->open_brace_ = token;
		body_open_ = true;
		return state_result::stay();
	}

	throw expected_token(token.location(), "'{'", token->to_string());
}

accept_result class_state::accept_child(std::unique_ptr<ast::ast_node> child) {
	if (!child) {
		// Type parameter / type argument lists write through pointers.
		return accept_result::stay();
	}
	child = node_->adopt_child(std::move(child));

	if (child->node_kind() == ast::ast_node::kind::expression) {
		node_->extends_expression_ =
			std::unique_ptr<const ast::expression_node>(
				static_cast<const ast::expression_node*>(child.release()));
		extends_done_ = true;
		return accept_result::stay();
	}
	if (child->node_kind() == ast::ast_node::kind::type_definition) {
		node_->implements_.emplace_back(
			std::unique_ptr<const ast::type_reference_node>(
				static_cast<const ast::type_reference_node*>(
					child.release())));
		return accept_result::stay();
	}
	node_->members_.emplace_back(std::unique_ptr<const ast::class_member_node>(
		static_cast<const ast::class_member_node*>(child.release())));
	return accept_result::stay();
}

abstract_class_dispatch_state::abstract_class_dispatch_state(
	lex::token abstract_keyword, bool ambient)
	: abstract_keyword_(std::move(abstract_keyword)), ambient_(ambient) {}

state_result abstract_class_dispatch_state::process(parser& /*p*/,
													const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();
	if (token.is<lex::tokens::class_token>()) {
		return state_result::push<class_state>(std::move(abstract_keyword_),
											   token, ambient_);
	}
	throw expected_token(token.location(), "'class'", token->to_string());
}

accept_result abstract_class_dispatch_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	return accept_result::complete(std::move(child));
}

class_method_tail_state::class_method_tail_state(ast::class_method_node* node,
												 bool require_body,
												 bool forbid_body)
	: node_(node), require_body_(require_body), forbid_body_(forbid_body) {}

state_result class_method_tail_state::process(parser& p,
											  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!params_started_) {
		if (token.is<lex::tokens::less_token>() &&
			node_->type_parameters_.empty()) {
			node_->less_than_ = token;
			return state_result::push<type_parameter_list_state>(
				&node_->type_parameters_, &node_->greater_than_);
		}
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			params_started_ = true;
			return state_result::push<parameter_list_state>(
				&node_->parameters_, &node_->close_paren_,
				ast::type_context{}, /*allow_initializers=*/true);
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (params_done_ && !return_pushed_ && !body_pushed_ &&
		token.is<lex::tokens::colon_token>()) {
		node_->colon_ = token;
		return_pushed_ = true;
		return state_result::push<return_type_state>(ast::type_context{});
	}

	if (params_done_ && !body_pushed_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			if (forbid_body_) {
				throw implementation_in_ambient_context(token.location());
			}
			body_pushed_ = true;
			ast::statement_context body_ctx;
			body_ctx.allow_return = true;
			return state_result::push<block_state>(token, body_ctx);
		}
		if (require_body_) {
			throw expected_token(token.location(), "'{'", token->to_string());
		}
		// Overload signature / ambient member.
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(nullptr);
		}
		if (token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			return state_result::complete(nullptr).reprocess();
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	throw expected_token(token.location(), "'('", token->to_string());
}

accept_result class_method_tail_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (body_pushed_) {
		node_->body_ = std::unique_ptr<const ast::block_statement_node>(
			static_cast<const ast::block_statement_node*>(child.release()));
		return accept_result::complete(nullptr);
	}
	if (return_pushed_ && !return_done_) {
		node_->return_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return_done_ = true;
		return accept_result::stay();
	}
	// Parameter / type parameter lists complete with nullptr.
	if (params_started_ && !params_done_) {
		params_done_ = true;
	}
	return accept_result::stay();
}

class_accessor_tail_state::class_accessor_tail_state(
	ast::class_accessor_node* node, bool require_body, bool forbid_body)
	: node_(node), require_body_(require_body), forbid_body_(forbid_body) {}

state_result class_accessor_tail_state::process(parser& p,
												const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!params_started_) {
		if (token.is<lex::tokens::open_paren_token>()) {
			node_->open_paren_ = token;
			params_started_ = true;
			return state_result::push<parameter_list_state>(
				&node_->parameters_, &node_->close_paren_,
				ast::type_context{}, /*allow_initializers=*/true);
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	if (params_done_ && !return_pushed_ && !body_pushed_ &&
		token.is<lex::tokens::colon_token>()) {
		node_->colon_ = token;
		return_pushed_ = true;
		return state_result::push<return_type_state>(ast::type_context{});
	}

	if (params_done_ && !body_pushed_) {
		if (token.is<lex::tokens::open_brace_token>()) {
			if (forbid_body_) {
				throw implementation_in_ambient_context(token.location());
			}
			body_pushed_ = true;
			ast::statement_context body_ctx;
			body_ctx.allow_return = true;
			return state_result::push<block_state>(token, body_ctx);
		}
		if (require_body_) {
			throw expected_token(token.location(), "'{'", token->to_string());
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			node_->semicolon_ = token;
			return state_result::complete(nullptr);
		}
		if (token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			return state_result::complete(nullptr).reprocess();
		}
		throw expected_token(token.location(), "'{'", token->to_string());
	}

	throw expected_token(token.location(), "'('", token->to_string());
}

accept_result class_accessor_tail_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (body_pushed_) {
		node_->body_ = std::unique_ptr<const ast::block_statement_node>(
			static_cast<const ast::block_statement_node*>(child.release()));
		return accept_result::complete(nullptr);
	}
	if (return_pushed_ && !return_done_) {
		node_->return_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		return_done_ = true;
		return accept_result::stay();
	}
	if (params_started_ && !params_done_) {
		params_done_ = true;
	}
	return accept_result::stay();
}

class_member_state::class_member_state(bool ambient) : ambient_(ambient) {}

void class_member_state::attach_decorators(ast::class_member_node& node) {
	if (member_decorators_.empty()) return;
	node.decorators_ = std::move(member_decorators_);
	member_decorators_.clear();
	for (auto& entry : node.decorators_) {
		std::unique_ptr<ast::ast_node> handle(
			const_cast<ast::expression_node*>(entry.expression.get()));
		handle = node.adopt_child(std::move(handle));
		handle.release();
	}
}

state_result class_member_state::dispatch_named(const lex::token& name_token) {
	property_ = std::make_unique<ast::class_property_node>();
	property_->modifiers_ = std::move(modifiers_);
	property_->name_.emplace(name_token);
	return state_result::stay();
}

state_result class_member_state::begin_signature(bool is_constructor) {
	method_ = std::make_unique<ast::class_method_node>(is_constructor);
	method_->modifiers_ = std::move(property_->modifiers_);
	method_->name_ = std::move(property_->name_);
	method_->question_ = std::move(property_->question_);
	method_->asterisk_ = std::move(asterisk_);
	property_.reset();
	// The caller decides whether the triggering token replays: the
	// `(`/`<` after a name does, the `constructor` keyword does not.
	return state_result::stay();
}

state_result class_member_state::process(parser& p, const lex::token& token) {
	if (expecting_ambient_initializer_) {
		// The `=` was consumed; TS1039 points at the initializer.
		if (token.is<lex::tokens::newline_token>()) {
			return state_result::stay();
		}
		throw initializers_not_allowed_in_ambient(token.location());
	}

	// --- resolve a captured modifier against the following token ---
	if (pending_modifier_) {
		if (is_member_continuation(token)) {
			// The keyword was the member name (`static = 1;`).
			lex::token name = std::move(pending_modifier_);
			pending_modifier_ = lex::token{};
			auto result = dispatch_named(name);
			return std::move(result).reprocess();
		}
		modifiers_.emplace_back(std::move(pending_modifier_));
		pending_modifier_ = lex::token{};
		return state_result::stay().reprocess();
	}

	// --- computed name / index signature scratch ---
	if (open_bracket_) {
		if (token.is<lex::tokens::newline_token>()) return state_result::stay();

		if (computed_expression_) {
			if (token.is<lex::tokens::close_bracket_token>()) {
				auto computed = ast::computed_property_name{
					std::move(open_bracket_), std::move(computed_expression_),
					token};
				open_bracket_ = lex::token{};
				computed_expression_pushed_ = false;
				if (accessor_node_) {
					accessor_node_->name_.emplace(std::move(computed));
					return state_result::stay();
				}
				property_ = std::make_unique<ast::class_property_node>();
				property_->modifiers_ = std::move(modifiers_);
				property_->name_.emplace(std::move(computed));
				return state_result::stay();
			}
			throw expected_token(token.location(), "']'", token->to_string());
		}

		if (computed_captured_) {
			if (token.is<lex::tokens::colon_token>() && !accessor_node_) {
				// `[name :` — an index signature; decorators never apply.
				if (!member_decorators_.empty()) {
					throw decorators_are_not_valid_here(
						member_decorators_.front().at.location());
				}
				index_pushed_ = true;
				lex::token key = std::move(computed_captured_);
				computed_captured_ = lex::token{};
				return state_result::push<type_index_signature_state>(
						   lex::token{}, std::move(open_bracket_),
						   std::move(key), ast::type_context{})
					.reprocess();
			}
			// The captured identifier begins the computed-name expression.
			computed_expression_pushed_ = true;
			auto seed = std::make_unique<ast::identifier_expression_node>(
				std::move(computed_captured_));
			computed_captured_ = lex::token{};
			return state_result::push<assignment_expression_state>(
					   std::move(seed), ast::expression_context{})
				.reprocess();
		}

		if (!computed_expression_pushed_) {
			if (detail::can_be_identifier(token) && !accessor_node_) {
				// Captured for the `name :` index-signature lookahead;
				// accessor names skip it (no index signatures there).
				lex::token normalized = token;
				detail::normalize_identifier(normalized);
				computed_captured_ = std::move(normalized);
				return state_result::stay();
			}
			computed_expression_pushed_ = true;
			return state_result::push<assignment_expression_state>()
				.reprocess();
		}

		throw expected_token(token.location(), "']'", token->to_string());
	}

	// --- property tail ---
	if (property_) {
		if (token.is<lex::tokens::question_token>() && !property_->question_ &&
			!property_->colon_ && !property_->eq_) {
			property_->question_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::exclamation_token>() &&
			!property_->exclamation_ && !property_->colon_ &&
			!property_->eq_) {
			property_->exclamation_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::open_paren_token>() ||
			token.is<lex::tokens::less_token>()) {
			return std::move(begin_signature(/*is_constructor=*/false))
				.reprocess();
		}
		if (token.is<lex::tokens::colon_token>() && !property_->colon_) {
			property_->colon_ = token;
			property_type_pushed_ = true;
			return state_result::push<type_expression_state>(
				ast::type_context{});
		}
		if (token.is<lex::tokens::eq_token>() && !property_->eq_) {
			if (ambient_) {
				// TS1039 points at the initializer, so wait for it.
				property_->eq_ = token;
				expecting_ambient_initializer_ = true;
				return state_result::stay();
			}
			property_->eq_ = token;
			property_init_pushed_ = true;
			return state_result::push<assignment_expression_state>(
				ast::expression_context{});
		}
		if (token.is<lex::tokens::semicolon_token>()) {
			property_->semicolon_ = token;
			attach_decorators(*property_);
			return state_result::complete(std::move(property_));
		}
		if (token.is<lex::tokens::newline_token>() ||
			token.is<lex::tokens::close_brace_token>() ||
			p.newline_before_current()) {
			attach_decorators(*property_);
			return state_result::complete(std::move(property_)).reprocess();
		}
		throw expected_token(token.location(), "';'", token->to_string());
	}

	// --- method signature tail (shared state) ---
	if (method_) {
		if (token.is<lex::tokens::newline_token>()) {
			return state_result::stay();
		}
		if (!tail_pushed_) {
			tail_pushed_ = true;
			return state_result::push<class_method_tail_state>(
					   method_.get(), /*require_body=*/false,
					   /*forbid_body=*/ambient_)
				.reprocess();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	// --- accessor tail ---
	if (accessor_node_) {
		if (token.is<lex::tokens::newline_token>()) {
			return state_result::stay();
		}
		if (!accessor_node_->name_) {
			if (token.is<lex::tokens::open_bracket_token>()) {
				open_bracket_ = token;
				return state_result::stay();
			}
			if (detail::can_be_property_name(token) ||
				detail::is_private_identifier(token) ||
				token.is<lex::tokens::constant_value_token>()) {
				accessor_node_->name_.emplace(token);
				return state_result::stay();
			}
			throw identifier_expected(token.location());
		}
		if (!tail_pushed_) {
			tail_pushed_ = true;
			return state_result::push<class_accessor_tail_state>(
					   accessor_node_.get(), /*require_body=*/false,
					   /*forbid_body=*/ambient_)
				.reprocess();
		}
		throw expected_token(token.location(), "'('", token->to_string());
	}

	// --- member start ---
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (token.is<lex::tokens::open_brace_token>() && !modifiers_.empty() &&
		modifiers_.back().is<lex::tokens::static_token>()) {
		// `static { ... }` initialization block; `return` stays illegal.
		if (!member_decorators_.empty()) {
			throw decorators_are_not_valid_here(
				member_decorators_.front().at.location());
		}
		if (ambient_) {
			throw implementation_in_ambient_context(token.location());
		}
		static_block_pushed_ = true;
		return state_result::push<block_state>(token,
											   ast::statement_context{});
	}

	if (token.is<lex::tokens::at_token>() && modifiers_.empty() &&
		!asterisk_) {
		// A member decorator; its expression is a left-hand-side
		// expression, like class decorators.
		pending_at_ = token;
		decorator_expression_pushed_ = true;
		return state_result::push<lhs_expression_state>();
	}

	if (is_member_modifier(token)) {
		pending_modifier_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::asterisk_token>() && !asterisk_) {
		asterisk_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::constructor_token>()) {
		property_ = std::make_unique<ast::class_property_node>();
		property_->modifiers_ = std::move(modifiers_);
		property_->name_.emplace(token);
		return begin_signature(/*is_constructor=*/true);
	}

	if ((token.is<lex::tokens::get_token>() ||
		 token.is<lex::tokens::set_token>()) &&
		!accessor_resolved_) {
		// `get name() {}` accessor, or a member simply named get/set —
		// resolved by the next token.
		accessor_keyword_ = token;
		accessor_resolved_ = true;
		return state_result::stay();
	}

	if (accessor_keyword_) {
		if (detail::can_be_property_name(token) ||
			detail::is_private_identifier(token) ||
			token.is<lex::tokens::constant_value_token>() ||
			token.is<lex::tokens::open_bracket_token>()) {
			accessor_node_ = std::make_unique<ast::class_accessor_node>(
				std::move(accessor_keyword_));
			accessor_node_->modifiers_ = std::move(modifiers_);
			accessor_keyword_ = lex::token{};
			return state_result::stay().reprocess();
		}
		// get/set was itself the member name.
		lex::token name = std::move(accessor_keyword_);
		accessor_keyword_ = lex::token{};
		auto result = dispatch_named(name);
		return std::move(result).reprocess();
	}

	if (token.is<lex::tokens::open_bracket_token>()) {
		open_bracket_ = token;
		return state_result::stay();
	}

	if (detail::can_be_property_name(token) ||
		detail::is_private_identifier(token) ||
		token.is<lex::tokens::constant_value_token>()) {
		return dispatch_named(token);
	}

	throw property_or_signature_expected(token.location());
}

accept_result class_member_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	if (decorator_expression_pushed_) {
		auto& entry = member_decorators_.emplace_back();
		entry.at = std::move(pending_at_);
		entry.expression = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		pending_at_ = lex::token{};
		decorator_expression_pushed_ = false;
		return accept_result::stay();
	}

	if (static_block_pushed_) {
		auto block = std::unique_ptr<const ast::block_statement_node>(
			static_cast<const ast::block_statement_node*>(child.release()));
		lex::token static_keyword = std::move(modifiers_.back());
		modifiers_.pop_back();
		auto node = std::make_unique<ast::class_static_block_node>(
			std::move(static_keyword), std::move(block));
		node->modifiers_ = std::move(modifiers_);
		return accept_result::complete(std::move(node));
	}

	if (index_pushed_) {
		auto sig = std::unique_ptr<const ast::index_signature_node>(
			static_cast<const ast::index_signature_node*>(child.release()));
		auto node = std::make_unique<ast::class_index_signature_node>(
			std::move(sig));
		node->modifiers_ = std::move(modifiers_);
		return accept_result::complete(std::move(node));
	}

	if (computed_expression_pushed_ && !computed_expression_) {
		computed_expression_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::stay();
	}

	if (property_type_pushed_) {
		property_->type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		property_type_pushed_ = false;
		return accept_result::stay();
	}
	if (property_init_pushed_) {
		property_->initializer_ =
			std::unique_ptr<const ast::expression_node>(
				static_cast<const ast::expression_node*>(child.release()));
		property_init_pushed_ = false;
		return accept_result::stay();
	}

	if (tail_pushed_) {
		// The shared tail completes with nullptr once the node is
		// fully written.
		if (method_) {
			attach_decorators(*method_);
			return accept_result::complete(std::move(method_));
		}
		attach_decorators(*accessor_node_);
		return accept_result::complete(std::move(accessor_node_));
	}
	return accept_result::stay();
}
