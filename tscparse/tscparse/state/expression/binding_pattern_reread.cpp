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

#include "binding_pattern_reread.hpp"
#include <tsclex/tokens/eq_token.hpp>
#include "../../ast/expression/array_literal_expression_node.hpp"
#include "../../ast/expression/conditional_expression_node.hpp"
#include "../../ast/expression/identifier_expression_node.hpp"
#include "../../ast/expression/non_null_expression_node.hpp"
#include "../../ast/expression/object_literal_expression_node.hpp"
#include "../../error/destructuring_pattern_expected.hpp"
#include "../../parser.hpp"
#include "../token_helpers.hpp"

using namespace tscc::parse::state;

namespace {

/// Reclaim a const cover node for dismantling. The cover expression is
/// owned by the caller and about to be destroyed either way; mutation
/// here is the sanctioned move-out, not a violation of the
/// const-after-complete convention.
template <typename Node>
std::unique_ptr<Node> reclaim(
	std::unique_ptr<const tscc::parse::ast::expression_node> expression) {
	return std::unique_ptr<Node>(
		const_cast<Node*>(static_cast<const Node*>(expression.release())));
}

const tscc::lex::source_location& target_location(
	const tscc::parse::ast::binding_target& target) {
	return target.is_identifier() ? target.identifier().location()
								  : target.pattern()->open_token().location();
}

}  // namespace

std::unique_ptr<tscc::parse::ast::binding_pattern>
detail::binding_pattern_reread::from_expression(
	parser& p, std::unique_ptr<const ast::expression_node> expression) {
	if (!expression) return nullptr;
	switch (expression->expression_kind()) {
		case ast::expression_node::kind::object_literal:
			return from_object(
				p, reclaim<ast::object_literal_expression_node>(
					   std::move(expression)));
		case ast::expression_node::kind::array_literal:
			return from_array(p, reclaim<ast::array_literal_expression_node>(
								     std::move(expression)));
		default:
			return nullptr;
	}
}

bool detail::binding_pattern_reread::fill_target(
	parser& p, std::unique_ptr<const ast::expression_node> value,
	ast::binding_element& element) {
	if (!value) return false;

	if (value->expression_kind() == ast::expression_node::kind::assignment) {
		// `b = 1` — the cover default splits into target + initializer.
		auto assign =
			reclaim<ast::assignment_expression_node>(std::move(value));
		if (!assign->op_.is<lex::tokens::eq_token>()) return false;
		element.eq = std::move(assign->op_);
		element.initializer = std::move(assign->value_);
		value = std::move(assign->target_);
	}

	if (value->expression_kind() == ast::expression_node::kind::identifier) {
		element.target.emplace(ast::binding_target{
			static_cast<const ast::identifier_expression_node&>(*value)
				.name()});
		return true;
	}
	auto nested = from_expression(p, std::move(value));
	if (!nested) return false;
	element.target.emplace(ast::binding_target{std::move(nested)});
	return true;
}

void detail::binding_pattern_reread::reparent_elements(
	ast::binding_pattern& pattern) {
	// Every piece moved out of a cover node still carries a parent
	// pointer into that (now dismantled) node; re-adopt them under the
	// pattern. The temporary unique_ptr is released, never owning.
	auto reparent = [&pattern](const ast::ast_node& child) {
		std::unique_ptr<ast::ast_node> handle(
			const_cast<ast::ast_node*>(&child));
		handle = pattern.adopt_child(std::move(handle));
		handle.release();
	};
	for (auto& element : pattern.elements_) {
		if (element.target && !element.target->is_identifier()) {
			reparent(*element.target->pattern());
		}
		if (element.initializer) {
			reparent(*element.initializer);
		}
		if (element.name && element.name->is_computed()) {
			reparent(element.name->computed()->expression());
		}
	}
}

void detail::binding_pattern_reread::enforce_rest_last(
	parser& p, const std::vector<ast::binding_element>& elements) {
	for (std::size_t i = 0; i + 1 < elements.size(); ++i) {
		if (elements[i].ellipsis) {
			// A grammar error — the re-read pattern still stands.
			p.report_grammar_error(
				std::make_exception_ptr(rest_element_must_be_last(
					target_location(*elements[i].target))));
			return;
		}
	}
}

std::unique_ptr<tscc::parse::ast::binding_pattern>
detail::binding_pattern_reread::from_object(
	parser& p,
	std::unique_ptr<const ast::object_literal_expression_node> literal) {
	auto* cover = const_cast<ast::object_literal_expression_node*>(
		literal.get());
	auto pattern = std::make_unique<ast::binding_pattern>(
		ast::binding_pattern::kind::object, std::move(cover->open_brace_));

	for (auto& member : cover->members_) {
		if (member.member) return nullptr;
		auto& element = pattern->elements_.emplace_back();

		if (member.ellipsis) {
			// An object rest binds an identifier only.
			if (!member.value ||
				member.value->expression_kind() !=
					ast::expression_node::kind::identifier) {
				return nullptr;
			}
			element.ellipsis = std::move(member.ellipsis);
			element.target.emplace(ast::binding_target{
				static_cast<const ast::identifier_expression_node&>(
					*member.value)
					.name()});
			continue;
		}

		if (member.colon) {
			element.name = std::move(member.name);
			element.colon = std::move(member.colon);
			if (!fill_target(p, std::move(member.value), element)) {
				return nullptr;
			}
			continue;
		}

		// Shorthand, possibly with a cover initializer (`{a = 1}`).
		if (!member.name || member.name->is_computed()) return nullptr;
		lex::token name = member.name->token();
		if (!detail::can_be_identifier(name)) return nullptr;
		detail::normalize_identifier(name);
		element.target.emplace(ast::binding_target{std::move(name)});
		element.eq = std::move(member.eq);
		element.initializer = std::move(member.initializer);
	}

	enforce_rest_last(p, pattern->elements_);
	reparent_elements(*pattern);
	pattern->close_ = std::move(cover->close_brace_);
	return pattern;
}

std::unique_ptr<tscc::parse::ast::binding_pattern>
detail::binding_pattern_reread::from_array(
	parser& p,
	std::unique_ptr<const ast::array_literal_expression_node> literal) {
	auto* cover =
		const_cast<ast::array_literal_expression_node*>(literal.get());
	auto pattern = std::make_unique<ast::binding_pattern>(
		ast::binding_pattern::kind::array, std::move(cover->open_bracket_));

	for (auto& item : cover->elements_) {
		auto& element = pattern->elements_.emplace_back();
		if (!item) continue;  // elision

		if (item->expression_kind() == ast::expression_node::kind::spread) {
			auto spread = reclaim<ast::spread_element_expression_node>(
				std::move(item));
			element.ellipsis = std::move(spread->ellipsis_);
			if (!fill_target(p, std::move(spread->expression_), element)) {
				return nullptr;
			}
			if (element.eq) {
				p.report_grammar_error(std::make_exception_ptr(
					rest_element_cannot_have_initializer(
						element.eq.location())));
			}
			continue;
		}

		if (!fill_target(p, std::move(item), element)) return nullptr;
	}

	enforce_rest_last(p, pattern->elements_);
	reparent_elements(*pattern);
	pattern->close_ = std::move(cover->close_bracket_);
	return pattern;
}
