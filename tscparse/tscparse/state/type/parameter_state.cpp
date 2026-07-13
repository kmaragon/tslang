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

#include "parameter_state.hpp"
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include <tsclex/tokens/override_token.hpp>
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/protected_token.hpp>
#include <tsclex/tokens/public_token.hpp>
#include <tsclex/tokens/question_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/triple_dot_token.hpp>
#include "../../error/expected_token.hpp"
#include "../../error/parameter_initializer_errors.hpp"
#include "../../error/private_identifiers_cannot_be_used_as_parameters.hpp"
#include "../../parser.hpp"
#include "../binding_pattern_state.hpp"
#include "../expression/assignment_expression_state.hpp"
#include "../expression/lhs_expression_state.hpp"
#include "../state_result.hpp"
#include "../token_helpers.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

namespace {

/// Signature contexts admit patterns but not their defaults: TS2371 at
/// the defaulted element, per Microsoft. Returns the first offending
/// location, if any.
const tscc::lex::source_location* find_pattern_default(
	const tscc::parse::ast::binding_pattern& pattern) {
	for (const auto& element : pattern.elements()) {
		if (element.eq) {
			return element.target
					   ? (element.target->is_identifier()
							  ? &element.target->identifier().location()
							  : &element.target->pattern()
									 ->open_token()
									 .location())
					   : &element.eq.location();
		}
		if (element.target && !element.target->is_identifier()) {
			if (const auto* nested =
					find_pattern_default(*element.target->pattern())) {
				return nested;
			}
		}
	}
	return nullptr;
}

}  // namespace

parameter_state::parameter_state(ast::type_context ctx, bool allow_initializer)
	: ctx_(ctx.nested()),
	  node_(std::make_unique<ast::parameter_node>()),
	  allow_initializer_(allow_initializer) {}

parameter_state::parameter_state(lex::token name, ast::type_context ctx,
								 bool allow_initializer)
	: ctx_(ctx.nested()),
	  node_(std::make_unique<ast::parameter_node>()),
	  name_done_(true),
	  allow_initializer_(allow_initializer) {
	node_->name_ = std::move(name);
}

parameter_state::parameter_state(lex::token name, lex::token question,
								 ast::type_context ctx, bool allow_initializer)
	: ctx_(ctx.nested()),
	  node_(std::make_unique<ast::parameter_node>()),
	  name_done_(true),
	  allow_initializer_(allow_initializer) {
	node_->name_ = std::move(name);
	node_->question_ = std::move(question);
}

parameter_state::parameter_state(
	std::unique_ptr<const ast::binding_pattern> pattern, ast::type_context ctx,
	bool allow_initializer)
	: ctx_(ctx.nested()),
	  node_(std::make_unique<ast::parameter_node>()),
	  name_done_(true),
	  allow_initializer_(allow_initializer) {
	if (!allow_initializer_) {
		if (const auto* location = find_pattern_default(*pattern)) {
			// Reported (with speculation deferral) on the next token.
			pattern_default_location_ = *location;
		}
	}
	node_->pattern_ = node_->adopt_child(std::unique_ptr<ast::binding_pattern>(
		const_cast<ast::binding_pattern*>(pattern.release())));
}

const tscc::lex::source_location& parameter_state::start_location() const {
	if (!node_->modifiers_.empty()) {
		return node_->modifiers_.front().location();
	}
	if (node_->ellipsis_) return node_->ellipsis_.location();
	if (node_->name_) return node_->name_.location();
	return node_->pattern_->open_token().location();
}

state_result parameter_state::process(parser& p,
									  const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (pattern_default_location_) {
		// A pattern default in a signature context (TS2371); reported
		// here so speculation deferral applies.
		auto location = *pattern_default_location_;
		pattern_default_location_.reset();
		p.report_grammar_error(std::make_exception_ptr(
			parameter_initializer_only_in_implementation(location)));
	}

	if (!name_done_) {
		if (token.is<lex::tokens::at_token>() && node_->modifiers_.empty() &&
			!node_->ellipsis_ && allow_initializer_) {
			// Parameter decorators (experimentalDecorators) parse in
			// value-parameter contexts; their legality under the
			// configured decorator flavor is a later-pass concern.
			pending_at_ = token;
			decorator_expression_pushed_ = true;
			return state_result::push<lhs_expression_state>();
		}
		// Parameter-property modifiers (`constructor(private readonly
		// x)`) — only constructors accept them (TS2369 elsewhere, a
		// later-pass concern), and only in value-parameter contexts.
		if (allow_initializer_ && !node_->ellipsis_ &&
			(token.is<lex::tokens::public_token>() ||
			 token.is<lex::tokens::private_token>() ||
			 token.is<lex::tokens::protected_token>() ||
			 token.is<lex::tokens::readonly_token>() ||
			 token.is<lex::tokens::override_token>())) {
			node_->modifiers_.emplace_back(token);
			return state_result::stay();
		}
		if (token.is<lex::tokens::triple_dot_token>() && !node_->ellipsis_) {
			node_->ellipsis_ = token;
			return state_result::stay();
		}
		if (token.is<lex::tokens::open_brace_token>() ||
			token.is<lex::tokens::open_bracket_token>()) {
			name_done_ = true;
			pattern_pushed_ = true;
			return state_result::push<binding_pattern_state>(token);
		}
		if (detail::is_private_identifier(token)) {
			throw private_identifiers_cannot_be_used_as_parameters(
				token.location());
		}
		if (token.is<lex::tokens::this_token>()) {
			node_->name_ = token;
			name_done_ = true;
			return state_result::stay();
		}
		if (!detail::can_be_identifier(token)) {
			throw expected_token(token.location(), "parameter name",
								 token->to_string());
		}
		lex::token normalized = token;
		detail::normalize_identifier(normalized);
		node_->name_ = std::move(normalized);
		name_done_ = true;
		return state_result::stay();
	}

	if (token.is<lex::tokens::question_token>() && !node_->question_ &&
		!node_->colon_) {
		node_->question_ = token;
		return state_result::stay();
	}

	if (token.is<lex::tokens::colon_token>() && !node_->colon_) {
		// allows_infer propagates: `T extends (a: infer P) => R ? P : never`
		// declares P inside a parameter annotation.
		node_->colon_ = token;
		return state_result::push<type_expression_state>(ctx_);
	}

	if (token.is<lex::tokens::eq_token>()) {
		// Both diagnostics point at the parameter, per Microsoft, and
		// both are grammar errors — the initializer still parses.
		if (node_->question_) {
			p.report_grammar_error(std::make_exception_ptr(
				parameter_question_mark_and_initializer(start_location())));
		} else if (!allow_initializer_) {
			p.report_grammar_error(std::make_exception_ptr(
				parameter_initializer_only_in_implementation(
					start_location())));
		}
		node_->eq_ = token;
		initializer_pushed_ = true;
		return state_result::push<assignment_expression_state>(
			ast::expression_context{});
	}

	return state_result::complete(std::move(node_)).reprocess();
}

accept_result parameter_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	child = node_->adopt_child(std::move(child));
	if (decorator_expression_pushed_) {
		auto& entry = node_->decorators_.emplace_back();
		entry.at = std::move(pending_at_);
		entry.expression = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		pending_at_ = lex::token{};
		decorator_expression_pushed_ = false;
		return accept_result::stay();
	}
	if (pattern_pushed_) {
		node_->pattern_ = std::unique_ptr<const ast::binding_pattern>(
			static_cast<const ast::binding_pattern*>(child.release()));
		pattern_pushed_ = false;
		if (!allow_initializer_) {
			if (const auto* location =
					find_pattern_default(*node_->pattern_)) {
				pattern_default_location_ = *location;
			}
		}
		return accept_result::stay();
	}
	if (initializer_pushed_) {
		node_->initializer_ = std::unique_ptr<const ast::expression_node>(
			static_cast<const ast::expression_node*>(child.release()));
		return accept_result::complete(std::move(node_));
	}
	node_->type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::stay();
}
