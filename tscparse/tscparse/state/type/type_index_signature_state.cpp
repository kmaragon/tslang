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

#include "type_index_signature_state.hpp"
#include <stdexcept>
#include <tsclex/tokens/close_bracket_token.hpp>
#include <tsclex/tokens/colon_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/open_bracket_token.hpp>
#include "../../ast/type/type_definition.hpp"
#include "../../error/expected_token.hpp"
#include "../state_result.hpp"
#include "type_expression_state.hpp"

using namespace tscc::parse::state;

type_index_signature_state::type_index_signature_state(
	lex::token readonly_token, ast::type_context ctx)
	: node_(std::make_unique<ast::index_signature_node>()), ctx_(ctx) {
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
}

type_index_signature_state::type_index_signature_state(
	lex::token readonly_token, lex::token open_bracket, lex::token key_name,
	ast::type_context ctx)
	: node_(std::make_unique<ast::index_signature_node>()), ctx_(ctx) {
	if (readonly_token) {
		node_->readonly_ = std::move(readonly_token);
	}
	node_->open_bracket_ = std::move(open_bracket);
	node_->key_name_ = std::move(key_name);
}

state_result type_index_signature_state::process(parser& /*p*/,
												 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!started_) {
		started_ = true;
		if (node_->open_bracket_) {
			return state_result::push<index_signature_key_colon_state>(this)
				.reprocess();
		}
		return state_result::push<index_signature_open_bracket_state>(this)
			.reprocess();
	}

	throw std::logic_error(
		"type_index_signature_state received unexpected token after chain "
		"completion");
}

accept_result type_index_signature_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(std::move(node_));
}

class index_signature_open_bracket_state::visitor
	: public basic_state_visitor {
public:
	visitor(index_signature_open_bracket_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::open_bracket_token&) const {
		s_->coord_->node_->open_bracket_ = token_;
		return state_result::push<index_signature_key_name_state>(s_->coord_);
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "'['", token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	index_signature_open_bracket_state* s_;
	const lex::token& token_;
};

index_signature_open_bracket_state::index_signature_open_bracket_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_open_bracket_state::process(
	parser& /*p*/, const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result index_signature_open_bracket_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

class index_signature_key_name_state::visitor : public basic_state_visitor {
public:
	visitor(index_signature_key_name_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::identifier_token&) const {
		s_->coord_->node_->key_name_ = token_;
		return state_result::push<index_signature_key_colon_state>(s_->coord_);
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "index key identifier",
							 token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	index_signature_key_name_state* s_;
	const lex::token& token_;
};

index_signature_key_name_state::index_signature_key_name_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_key_name_state::process(parser& /*p*/,
													 const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result index_signature_key_name_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

class index_signature_key_colon_state::visitor : public basic_state_visitor {
public:
	visitor(index_signature_key_colon_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::colon_token&) const {
		s_->coord_->node_->key_colon_ = token_;
		return state_result::push<index_signature_key_type_state>(s_->coord_);
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "':'", token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	index_signature_key_colon_state* s_;
	const lex::token& token_;
};

index_signature_key_colon_state::index_signature_key_colon_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_key_colon_state::process(parser& /*p*/,
													  const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result index_signature_key_colon_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

index_signature_key_type_state::index_signature_key_type_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_key_type_state::process(parser& /*p*/,
													 const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();

	if (!type_done_) {
		return state_result::push<type_expression_state>(coord_->ctx())
			.reprocess();
	}

	if (token.is<lex::tokens::close_bracket_token>()) {
		coord_->node_->close_bracket_ = token;
		return state_result::push<index_signature_value_colon_state>(coord_);
	}

	throw expected_token(token.location(), "']'", token->to_string());
}

accept_result index_signature_key_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	// First accept_child: the key type from type_expression_state.
	// Second accept_child: the downstream chain completing (nullptr).
	if (!type_done_) {
		coord_->node_->key_type_ = std::unique_ptr<const ast::type_definition>(
			static_cast<const ast::type_definition*>(child.release()));
		type_done_ = true;
		return accept_result::stay();
	}
	return accept_result::complete(nullptr);
}

class index_signature_value_colon_state::visitor
	: public basic_state_visitor {
public:
	visitor(index_signature_value_colon_state* s,
			const lex::source_location& loc, const lex::token& token) noexcept
		: basic_state_visitor(s, loc), s_(s), token_(token) {}

	state_result operator()(const lex::tokens::colon_token&) const {
		s_->coord_->node_->colon_ = token_;
		return state_result::push<index_signature_value_type_state>(
			s_->coord_);
	}

	[[noreturn]] state_result operator()(
		const lex::tokens::basic_token&) const {
		throw expected_token(location, "':'", token_->to_string());
	}

	using basic_state_visitor::operator();

private:
	index_signature_value_colon_state* s_;
	const lex::token& token_;
};

index_signature_value_colon_state::index_signature_value_colon_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_value_colon_state::process(
	parser& /*p*/, const lex::token& token) {
	return token.visit(visitor{this, token.location(), token});
}

accept_result index_signature_value_colon_state::accept_child(
	std::unique_ptr<ast::ast_node> /*child*/) {
	return accept_result::complete(nullptr);
}

index_signature_value_type_state::index_signature_value_type_state(
	type_index_signature_state* coord)
	: coord_(coord) {}

state_result index_signature_value_type_state::process(
	parser& /*p*/, const lex::token& token) {
	if (token.is<lex::tokens::newline_token>()) return state_result::stay();
	return state_result::push<type_expression_state>(coord_->ctx()).reprocess();
}

accept_result index_signature_value_type_state::accept_child(
	std::unique_ptr<ast::ast_node> child) {
	coord_->node_->value_type_ = std::unique_ptr<const ast::type_definition>(
		static_cast<const ast::type_definition*>(child.release()));
	return accept_result::complete(nullptr);
}
