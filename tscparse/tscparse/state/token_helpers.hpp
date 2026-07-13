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

#pragma once

#include <tsclex/token.hpp>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/global_token.hpp>
#include <tsclex/tokens/of_token.hpp>
#include <tsclex/tokens/using_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/default_token.hpp>
#include <tsclex/tokens/from_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/require_token.hpp>
#include <tsclex/tokens/type_token.hpp>

namespace tscc::parse {
class parser;
}

namespace tscc::parse::state::detail {

/**
 * \brief Split the leading `>` off a greedily lexed compound token
 *
 * The lexer scans `>>`, `>>>`, `>=`, `>>=`, and `>>>=` as single
 * tokens, but nested type argument/parameter lists consume one `>` at
 * a time (`Array<Array<string>>`, `type A<T extends B<C>= D>`). When
 * the token is one of these compounds, installs the remainder as the
 * parser's substituted current token (one column further along) and
 * returns a synthesized greater_token at the original location. The
 * caller completes with reprocess so the remainder is seen next.
 *
 * Returns an empty token if the token is not a splittable compound.
 */
[[nodiscard]] lex::token split_first_greater(parser& p,
											 const lex::token& token);

/**
 * \brief Check if a token can serve as an identifier
 *
 * TypeScript allows contextual keywords as identifiers in many
 * positions. This accepts identifier_token and all non-reserved keywords
 * that can appear where an identifier is expected.
 */
inline bool can_be_identifier(const lex::token& token) {
	struct visitor {
		bool operator()(const lex::tokens::identifier_token&) const {
			return true;
		}
		bool operator()(const lex::tokens::type_token&) const { return true; }
		bool operator()(const lex::tokens::from_token&) const { return true; }
		bool operator()(const lex::tokens::as_token&) const { return true; }
		bool operator()(const lex::tokens::assert_token&) const { return true; }
		bool operator()(const lex::tokens::require_token&) const {
			return true;
		}
		bool operator()(const lex::tokens::async_token&) const { return true; }
		bool operator()(const lex::tokens::of_token&) const { return true; }
		bool operator()(const lex::tokens::using_token&) const { return true; }
		bool operator()(const lex::tokens::global_token&) const {
			return true;
		}
		bool operator()(const lex::tokens::basic_token&) const { return false; }
	};
	return token.visit(visitor{});
}

/**
 * \brief Check if a token can serve as a named import specifier name
 *
 * In addition to identifiers, named imports accept string literals
 * and the default keyword: import { "string-name" as x } or
 * import { default as x }.
 */
inline bool can_be_specifier_name(const lex::token& token) {
	return can_be_identifier(token) ||
		   token.is<lex::tokens::constant_value_token>() ||
		   token.is<lex::tokens::default_token>();
}

/**
 * \brief Check if a token can serve as a property name
 *
 * TypeScript property names admit identifiers, string and numeric
 * literals, and every keyword (`{ type: T }`, `{ if(): void }`).
 * Computed property names (`[expr]`) are handled separately at the
 * member dispatch level, not here.
 */
[[nodiscard]] bool can_be_property_name(const lex::token& token);

/**
 * \brief Check if a token can begin an expression
 *
 * Mirrors Microsoft's isStartOfExpression: identifiers (contextual
 * keywords and `#private` names included), literals, template heads,
 * regex, `this`/`super`, `(`/`[`/`{`, prefix operators, update
 * operators, `new`, `function`, `class`, `import`, `yield`, `await`,
 * `<` (angle assertion), and `@` (decorated class expressions).
 * Used by the `f<T>(x)` speculation to decide instantiation
 * expressions: type arguments followed by a non-expression-start
 * commit; an expression start re-reads as a comparison.
 */
[[nodiscard]] bool is_start_of_expression(const lex::token& token);

/**
 * \brief Check if a token is a private identifier (`#name`)
 *
 * The lexer scans `#` followed by an identifier into a single
 * identifier_token whose name keeps the leading `#`, mirroring
 * Microsoft's PrivateIdentifier scanner token.
 */
inline bool is_private_identifier(const lex::token& token) {
	struct visitor {
		bool operator()(const lex::tokens::identifier_token& id) const {
			return !id.id().empty() && id.id().front() == '#';
		}
		bool operator()(const lex::tokens::basic_token&) const {
			return false;
		}
	};
	return token.visit(visitor{});
}

/**
 * \brief Normalize a contextual keyword token to an identifier_token
 *
 * If the token is a contextual keyword that can serve as an identifier
 * (type, from, as, assert, require) but is not already an identifier_token,
 * replaces its variant payload in place with an identifier_token whose
 * name is the keyword text. Source location is preserved.
 *
 * No-op if the token is already an identifier_token or is not a
 * contextual keyword.
 */
inline void normalize_identifier(lex::token& tok) {
	if (tok.is<lex::tokens::identifier_token>())
		return;
	if (!can_be_identifier(tok))
		return;

	static const std::u32string kw_type    = U"type";
	static const std::u32string kw_from    = U"from";
	static const std::u32string kw_as      = U"as";
	static const std::u32string kw_assert  = U"assert";
	static const std::u32string kw_require = U"require";
	static const std::u32string kw_async   = U"async";
	static const std::u32string kw_of      = U"of";
	static const std::u32string kw_using   = U"using";
	static const std::u32string kw_global  = U"global";

	struct name_visitor {
		const std::u32string* operator()(const lex::tokens::type_token&) const { return &kw_type; }
		const std::u32string* operator()(const lex::tokens::from_token&) const { return &kw_from; }
		const std::u32string* operator()(const lex::tokens::as_token&) const { return &kw_as; }
		const std::u32string* operator()(const lex::tokens::assert_token&) const { return &kw_assert; }
		const std::u32string* operator()(const lex::tokens::require_token&) const { return &kw_require; }
		const std::u32string* operator()(const lex::tokens::async_token&) const { return &kw_async; }
		const std::u32string* operator()(const lex::tokens::of_token&) const { return &kw_of; }
		const std::u32string* operator()(const lex::tokens::using_token&) const { return &kw_using; }
		const std::u32string* operator()(const lex::tokens::global_token&) const { return &kw_global; }
		const std::u32string* operator()(const lex::tokens::basic_token&) const { return nullptr; }
	};

	const auto* name = tok.visit(name_visitor{});
	if (name)
		tok.emplace_token<lex::tokens::identifier_token>(tok.location(), *name);
}

}  // namespace tscc::parse::state::detail
