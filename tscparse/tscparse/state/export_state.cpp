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

#include "export_state.hpp"
#include <tsclex/tokens/asterisk_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/interface_token.hpp>
#include <tsclex/tokens/module_token.hpp>
#include <tsclex/tokens/namespace_token.hpp>
#include <tsclex/tokens/open_brace_token.hpp>
#include <tsclex/tokens/type_token.hpp>
#include "../ast/exportable_node.hpp"
#include "../error/declaration_or_statement_expected.hpp"
#include "../error/export_assignment_not_at_top_level.hpp"
#include "../error/export_default_not_at_top_level.hpp"
#include "declare_state.hpp"
#include "export/export_assignment_state.hpp"
#include "export/export_star_state.hpp"
#include "export/named_export_state.hpp"
#include "import_state.hpp"
#include "interface_state.hpp"
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/at_token.hpp>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/class_token.hpp>
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/enum_token.hpp>
#include <tsclex/tokens/function_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include "../ast/statement/statement_context.hpp"
#include "../ast/statement/variable_statement_node.hpp"
#include "class_state.hpp"
#include "decorated_class_state.hpp"
#include "enum_state.hpp"
#include "export/export_default_state.hpp"
#include "function_state.hpp"
#include "namespace_state.hpp"
#include "statement/contextual_dispatch_states.hpp"
#include "statement/variable_statement_state.hpp"
#include "state_result.hpp"
#include "type_state.hpp"

using namespace tscc;
using namespace tscc::parse;
using namespace tscc::parse::state;

namespace {

/**
 * \brief Visitor for routing the token after `export`
 *
 * Inherits from basic_state_visitor which provides the fallback
 * that throws declaration_or_statement_expected (TS1128).
 */
class export_visitor : public basic_state_visitor {
public:
	export_visitor(parser_state* s,
				   const lex::source_location& loc,
				   const lex::token& export_keyword,
				   const lex::token& token,
				   bool module_like) noexcept
		: basic_state_visitor(s, loc),
		  export_keyword_(export_keyword),
		  token_(token),
		  module_like_(module_like) {}

	state_result operator()(const lex::tokens::type_token&) const {
		return state_result::push<type_state>(token_);
	}

	state_result operator()(const lex::tokens::interface_token&) const {
		return state_result::push<interface_state>(token_);
	}

	state_result operator()(const lex::tokens::namespace_token&) const {
		return state_result::push<namespace_state>(token_, false);
	}

	state_result operator()(const lex::tokens::module_token&) const {
		return state_result::push<namespace_state>(token_, false);
	}

	state_result operator()(const lex::tokens::import_token&) const {
		return state_result::push<import_state>(token_, /*equals_only=*/true);
	}

	state_result operator()(const lex::tokens::declare_token&) const {
		return state_result::push<declare_state>(token_);
	}

	state_result operator()(const lex::tokens::default_token&) const {
		if (!module_like_)
			throw export_default_not_at_top_level(location);
		// One default per module (TS2528) is module-scope bookkeeping.
		return state_result::push<export_default_state>(export_keyword_,
														token_);
	}

	state_result operator()(const lex::tokens::as_token&) const {
		// UMD `export as namespace Name;`.
		return state_result::push<export_as_namespace_state>(export_keyword_,
															 token_);
	}

	state_result operator()(const lex::tokens::function_token&) const {
		return state_result::push<function_state>(token_);
	}
	state_result operator()(const lex::tokens::class_token&) const {
		return state_result::push<class_state>(token_);
	}
	state_result operator()(const lex::tokens::abstract_token&) const {
		return state_result::push<abstract_class_dispatch_state>(token_);
	}
	state_result operator()(const lex::tokens::at_token&) const {
		// `export @dec class` — the decorators ride before the class.
		return state_result::push<decorated_class_state>(
			token_, /*allow_export=*/false, /*allow_anonymous=*/false);
	}
	state_result operator()(const lex::tokens::async_token&) const {
		return state_result::push<async_function_dispatch_state>(token_);
	}
	state_result operator()(const lex::tokens::enum_token&) const {
		return state_result::push<enum_state>(lex::token{}, token_);
	}
	state_result operator()(const lex::tokens::var_token&) const {
		return state_result::push<variable_statement_state>(
			token_, ast::statement_context{});
	}
	state_result operator()(const lex::tokens::let_token&) const {
		return state_result::push<variable_statement_state>(
			token_, ast::statement_context{});
	}
	state_result operator()(const lex::tokens::const_token&) const {
		return state_result::push<variable_statement_state>(
			token_, ast::statement_context{});
	}

	state_result operator()(const lex::tokens::eq_token&) const {
		if (!module_like_)
			throw export_assignment_not_at_top_level(location);
		return state_result::push<export_assignment_state>(token_);
	}

	state_result operator()(const lex::tokens::asterisk_token&) const {
		return state_result::push<export_star_state>(token_);
	}

	state_result operator()(const lex::tokens::open_brace_token&) const {
		return state_result::push<named_export_state>();
	}

	using basic_state_visitor::operator();

private:
	const lex::token& export_keyword_;
	const lex::token& token_;
	bool module_like_;
};

}  // namespace

export_state::export_state(lex::token export_keyword, bool module_like)
	: export_keyword_(std::move(export_keyword)), module_like_(module_like) {}

state_result export_state::process(parser& /*p*/, const lex::token& token) {
	return token.visit(export_visitor{this, token.location(),
									  export_keyword_, token, module_like_});
}

accept_result export_state::accept_child(std::unique_ptr<ast::ast_node> child) {
	if (ast::ast_node::is_exportable(child->node_kind())) {
		static_cast<ast::exportable_node*>(child.get())
			->set_export_keyword(std::move(export_keyword_));
	} else if (child->node_kind() == ast::ast_node::kind::statement) {
		// `export const x = 1;` — variable statements are not on the
		// exportable branch of the kind enum.
		static_cast<ast::variable_statement_node*>(child.get())
			->set_export_keyword(std::move(export_keyword_));
	}
	return accept_result::complete(std::move(child));
}
