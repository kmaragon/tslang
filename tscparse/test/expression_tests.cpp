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

#include <catch2/catch_test_macros.hpp>
#include <tsclex/tokens/as_token.hpp>
#include <tsclex/tokens/comma_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/double_asterisk_token.hpp>
#include <tsclex/tokens/double_bar_token.hpp>
#include <tsclex/tokens/double_question_token.hpp>
#include <tsclex/tokens/dot_token.hpp>
#include <tsclex/tokens/eq_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/in_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/plus_eq_token.hpp>
#include <tsclex/tokens/plus_token.hpp>
#include <tsclex/tokens/question_dot_token.hpp>
#include <tsclex/tokens/satisfies_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tscparse/ast/class_member_nodes.hpp>
#include <tscparse/ast/expression/array_literal_expression_node.hpp>
#include <tscparse/ast/expression/arrow_function_expression_node.hpp>
#include <tscparse/ast/expression/binary_expression_node.hpp>
#include <tscparse/ast/expression/call_expression_node.hpp>
#include <tscparse/ast/expression/conditional_expression_node.hpp>
#include <tscparse/ast/expression/identifier_expression_node.hpp>
#include <tscparse/ast/expression/literal_expression_node.hpp>
#include <tscparse/ast/expression/member_access_expression_node.hpp>
#include <tscparse/ast/expression/non_null_expression_node.hpp>
#include <tscparse/ast/expression/object_literal_expression_node.hpp>
#include <tscparse/ast/expression/paren_expression_node.hpp>
#include <tscparse/ast/expression/template_literal_expression_node.hpp>
#include <tscparse/ast/expression/type_assertion_expression_node.hpp>
#include <tscparse/ast/expression/unary_expression_node.hpp>
#include <tscparse/ast/statement/block_statement_node.hpp>
#include <tscparse/ast/statement/jump_statement_nodes.hpp>
#include <tscparse/ast/statement/expression_statement_node.hpp>
#include <tscparse/error/expected_token.hpp>
#include <tscparse/error/expression_expected.hpp>
#include <tscparse/error/statements_not_allowed_in_ambient.hpp>
#include "test_helpers.hpp"

using tscc::parse::ast::expression_node;

static const expression_node& parse_expression(const std::string& input) {
	auto& stmt =
		test_utils::parse_node<tscc::parse::ast::expression_statement_node>(
			input);
	return stmt.expression();
}

TEST_CASE("expression statements", "[parser][expression]") {
	SECTION("identifier with semicolon") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("foo;");
		REQUIRE(stmt.semicolon());
		REQUIRE(stmt.expression().expression_kind() ==
				expression_node::kind::identifier);
	}

	SECTION("ASI — no semicolon at EOF") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("foo");
		REQUIRE(!stmt.semicolon());
	}

	SECTION("ASI — newline separates statements") {
		auto r = test_utils::parse_source("foo\nbar");
		REQUIRE(r.root->children().size() == 2);
	}

	SECTION("missing semicolon on the same line is TS1005") {
		REQUIRE_THROWS_AS(test_utils::parse_source("foo bar;"),
						  tscc::parse::expected_token);
	}

	SECTION("statements are illegal in ambient contexts") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare module \"m\" { foo(); }"),
			tscc::parse::statements_not_allowed_in_ambient);
	}
}

TEST_CASE("primary expressions", "[parser][expression]") {
	SECTION("literals") {
		REQUIRE(parse_expression("42;").expression_kind() ==
				expression_node::kind::literal);
		REQUIRE(parse_expression("\"hi\";").expression_kind() ==
				expression_node::kind::literal);
		REQUIRE(parse_expression("true;").expression_kind() ==
				expression_node::kind::literal);
		REQUIRE(parse_expression("null;").expression_kind() ==
				expression_node::kind::literal);
	}

	SECTION("this") {
		REQUIRE(parse_expression("this;").expression_kind() ==
				expression_node::kind::this_expr);
	}

	SECTION("parenthesized expression") {
		auto& expr = parse_expression("(foo);");
		REQUIRE(expr.expression_kind() == expression_node::kind::paren);
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		REQUIRE(paren.expression().expression_kind() ==
				expression_node::kind::identifier);
	}

	SECTION("comma inside parens folds to a comma binary") {
		auto& expr = parse_expression("(a, b);");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		REQUIRE(paren.expression().expression_kind() ==
				expression_node::kind::binary);
	}

	SECTION("empty parens without arrow is TS1109") {
		REQUIRE_THROWS_AS(test_utils::parse_source("();"),
						  tscc::parse::expression_expected);
	}

	SECTION("trailing comma in a paren expression is TS1109") {
		REQUIRE_THROWS_AS(test_utils::parse_source("(a,);"),
						  tscc::parse::expression_expected);
	}

	SECTION("trailing comma is fine on an arrow head") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("(a,) => a;");
		REQUIRE(stmt.expression().expression_kind() ==
				expression_node::kind::arrow_function);
	}
}

TEST_CASE("array and object literals", "[parser][expression]") {
	SECTION("array with elision and spread") {
		auto& expr = parse_expression("[1, , 2, ...rest];");
		auto& arr = static_cast<
			const tscc::parse::ast::array_literal_expression_node&>(expr);
		REQUIRE(arr.elements().size() == 4);
		REQUIRE(arr.elements()[0] != nullptr);
		REQUIRE(arr.elements()[1] == nullptr);
		REQUIRE(arr.elements()[3]->expression_kind() ==
				expression_node::kind::spread);
	}

	SECTION("empty array") {
		auto& expr = parse_expression("[];");
		auto& arr = static_cast<
			const tscc::parse::ast::array_literal_expression_node&>(expr);
		REQUIRE(arr.elements().empty());
	}

	SECTION("object literal must be parenthesized at statement start") {
		// A statement-start `{` always opens a block (the grammar's
		// permanent cover rule, not a gap); via parens it is an object
		// literal. The companion section below pins the block reading.
		auto& expr = parse_expression("({ a: 1, b, ...rest });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members().size() == 3);
		REQUIRE(!obj.members()[0].name->is_computed());
		REQUIRE(obj.members()[0].value != nullptr);
		REQUIRE(obj.members()[1].value == nullptr);  // shorthand
		REQUIRE(obj.members()[2].ellipsis);
	}

	SECTION("unparenthesized braces at statement start are a block") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::block_statement_node>("{ a: 1 };");
		// ... whose content is the labeled statement `a: 1`.
		REQUIRE(stmt.statements().size() == 1);
		auto* labeled = dynamic_cast<const tscc::parse::ast::statement_node*>(
			stmt.statements()[0].get());
		REQUIRE(labeled != nullptr);
		REQUIRE(labeled->statement_kind() ==
				tscc::parse::ast::statement_node::kind::labeled_statement);
	}

	SECTION("semicolon separator in object literal is TS1005") {
		REQUIRE_THROWS_AS(test_utils::parse_source("({ a: 1; b: 2 });"),
						  tscc::parse::expected_token);
	}
}

TEST_CASE("member access, calls and news", "[parser][expression]") {
	SECTION("dotted chain with call") {
		auto& expr = parse_expression("a.b.c(1, 2);");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
		auto& call =
			static_cast<const tscc::parse::ast::call_expression_node&>(expr);
		REQUIRE(call.arguments().size() == 2);
		REQUIRE(call.callee().expression_kind() ==
				expression_node::kind::member_access);
	}

	SECTION("keyword property names") {
		auto& expr = parse_expression("a.type;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::member_access);
	}

	SECTION("element access") {
		auto& expr = parse_expression("a[0][\"key\"];");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::element_access);
	}

	SECTION("optional chaining") {
		auto& expr = parse_expression("a?.b?.[0]?.();");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
		auto& call =
			static_cast<const tscc::parse::ast::call_expression_node&>(expr);
		REQUIRE(call.optional());
	}

	SECTION("non-null assertion") {
		auto& expr = parse_expression("a!.b;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::member_access);
		auto& access = static_cast<
			const tscc::parse::ast::member_access_expression_node&>(expr);
		REQUIRE(access.object().expression_kind() ==
				expression_node::kind::non_null);
	}

	SECTION("new with arguments then member") {
		auto& expr = parse_expression("new Foo(1).bar;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::member_access);
		auto& access = static_cast<
			const tscc::parse::ast::member_access_expression_node&>(expr);
		REQUIRE(access.object().expression_kind() ==
				expression_node::kind::new_expr);
	}

	SECTION("new without arguments") {
		auto& expr = parse_expression("new Foo;");
		auto& nw =
			static_cast<const tscc::parse::ast::new_expression_node&>(expr);
		REQUIRE(!nw.has_arguments());
	}

	SECTION("new binds the member chain before the arguments") {
		auto& expr = parse_expression("new a.b.C(1);");
		auto& nw =
			static_cast<const tscc::parse::ast::new_expression_node&>(expr);
		REQUIRE(nw.has_arguments());
		REQUIRE(nw.callee().expression_kind() ==
				expression_node::kind::member_access);
	}

	SECTION("spread argument") {
		auto& expr = parse_expression("f(...args);");
		auto& call =
			static_cast<const tscc::parse::ast::call_expression_node&>(expr);
		REQUIRE(call.arguments().size() == 1);
		REQUIRE(call.arguments()[0]->expression_kind() ==
				expression_node::kind::spread);
	}

	SECTION("empty argument slot is TS1109") {
		REQUIRE_THROWS_AS(test_utils::parse_source("f(,);"),
						  tscc::parse::expression_expected);
	}

	SECTION("tagged template") {
		auto& expr = parse_expression("tag`a${x}b`;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::tagged_template);
	}
}

TEST_CASE("operator expressions", "[parser][expression]") {
	SECTION("precedence: a + b * c") {
		auto& expr = parse_expression("a + b * c;");
		auto& add =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(add.op().is<tscc::lex::tokens::plus_token>());
		REQUIRE(add.right().expression_kind() ==
				expression_node::kind::binary);
	}

	SECTION("left associativity: a - b - c") {
		auto& expr = parse_expression("a - b - c;");
		auto& outer =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(outer.left().expression_kind() ==
				expression_node::kind::binary);
	}

	SECTION("right associativity: a ** b ** c") {
		auto& expr = parse_expression("a ** b ** c;");
		auto& outer =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(outer.op().is<tscc::lex::tokens::double_asterisk_token>());
		REQUIRE(outer.right().expression_kind() ==
				expression_node::kind::binary);
	}

	SECTION("logical and nullish need parentheses to mix") {
		auto& expr = parse_expression("(a && b || c) ?? d;");
		auto& outer =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(outer.op().is<tscc::lex::tokens::double_question_token>());
	}

	SECTION("relational in") {
		auto& expr = parse_expression("\"x\" in obj;");
		auto& bin =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(bin.op().is<tscc::lex::tokens::in_token>());
	}

	SECTION("prefix unary chain") {
		auto& expr = parse_expression("!!ready;");
		REQUIRE(expr.expression_kind() == expression_node::kind::unary);
		auto& outer =
			static_cast<const tscc::parse::ast::unary_expression_node&>(expr);
		REQUIRE(outer.operand().expression_kind() ==
				expression_node::kind::unary);
	}

	SECTION("typeof") {
		auto& expr = parse_expression("typeof x;");
		REQUIRE(expr.expression_kind() == expression_node::kind::unary);
	}

	SECTION("update expressions") {
		auto& pre = parse_expression("++a;");
		REQUIRE(pre.expression_kind() == expression_node::kind::update);
		auto& post = parse_expression("a++;");
		REQUIRE(post.expression_kind() == expression_node::kind::update);
	}

	SECTION("postfix update does not bind across lines") {
		// `a\n++b` is two statements per ASI.
		auto r = test_utils::parse_source("a\n++b");
		REQUIRE(r.root->children().size() == 2);
	}

	SECTION("conditional expression") {
		auto& expr = parse_expression("c ? 1 : 2;");
		REQUIRE(expr.expression_kind() == expression_node::kind::conditional);
	}

	SECTION("nested ternary in the false branch") {
		auto& expr = parse_expression("a ? 1 : b ? 2 : 3;");
		auto& cond = static_cast<
			const tscc::parse::ast::conditional_expression_node&>(expr);
		REQUIRE(cond.when_false().expression_kind() ==
				expression_node::kind::conditional);
	}

	SECTION("ternary colon wins over arrow return type") {
		auto& expr = parse_expression("c ? (x) : y;");
		REQUIRE(expr.expression_kind() == expression_node::kind::conditional);
	}

	SECTION("assignment chains right") {
		auto& expr = parse_expression("a = b = 1;");
		auto& assign = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(expr);
		REQUIRE(assign.value().expression_kind() ==
				expression_node::kind::assignment);
	}

	SECTION("compound assignment") {
		auto& expr = parse_expression("a += 2;");
		auto& assign = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(expr);
		REQUIRE(assign.op().is<tscc::lex::tokens::plus_eq_token>());
	}

	SECTION("comma sequence at statement level") {
		auto& expr = parse_expression("a, b, c;");
		auto& outer =
			static_cast<const tscc::parse::ast::binary_expression_node&>(expr);
		REQUIRE(outer.op().is<tscc::lex::tokens::comma_token>());
	}

	SECTION("as and satisfies") {
		auto& as_expr = parse_expression("x as string;");
		REQUIRE(as_expr.expression_kind() ==
				expression_node::kind::type_assertion);
		auto& assertion = static_cast<
			const tscc::parse::ast::type_assertion_expression_node&>(as_expr);
		REQUIRE(assertion.keyword().is<tscc::lex::tokens::as_token>());
		REQUIRE(assertion.type() != nullptr);

		auto& sat = parse_expression("x satisfies string;");
		REQUIRE(sat.expression_kind() ==
				expression_node::kind::type_assertion);
	}

	SECTION("as const") {
		auto& expr = parse_expression("x as const;");
		auto& assertion = static_cast<
			const tscc::parse::ast::type_assertion_expression_node&>(expr);
		REQUIRE(assertion.type() == nullptr);
		REQUIRE(assertion.const_keyword());
	}

	SECTION("as binds at relational precedence") {
		auto& expr = parse_expression("x as string === y;");
		REQUIRE(expr.expression_kind() == expression_node::kind::binary);
	}
}

TEST_CASE("template literal expressions", "[parser][expression]") {
	SECTION("plain and substituted") {
		auto& expr = parse_expression("`a${x}b`;");
		auto& tmpl = static_cast<
			const tscc::parse::ast::template_literal_expression_node&>(expr);
		REQUIRE(tmpl.head());
		REQUIRE(tmpl.spans().size() == 1);
		REQUIRE(tmpl.spans()[0].expression->expression_kind() ==
				expression_node::kind::identifier);
	}

	SECTION("full expressions inside substitutions") {
		auto& expr = parse_expression("`v=${a + b(1)}`;");
		auto& tmpl = static_cast<
			const tscc::parse::ast::template_literal_expression_node&>(expr);
		REQUIRE(tmpl.spans().size() == 1);
		REQUIRE(tmpl.spans()[0].expression->expression_kind() ==
				expression_node::kind::binary);
	}
}

TEST_CASE("arrow functions", "[parser][expression]") {
	SECTION("bare identifier parameter") {
		auto& expr = parse_expression("x => x + 1;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::arrow_function);
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 1);
		REQUIRE(arrow.return_type() == nullptr);
	}

	SECTION("empty parameter list") {
		auto& expr = parse_expression("() => 1;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().empty());
	}

	SECTION("multiple dual-reading parameters") {
		auto& expr = parse_expression("(a, b) => a;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 2);
	}

	SECTION("annotated parameters") {
		auto& expr = parse_expression("(a: string, b?: number) => a;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 2);
		REQUIRE(arrow.parameters()[0]->type() != nullptr);
		REQUIRE(arrow.parameters()[1]->is_optional());
	}

	SECTION("rest parameter") {
		auto& expr = parse_expression("(...args: string[]) => args;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 1);
		REQUIRE(arrow.parameters()[0]->is_rest());
	}

	SECTION("defaulted parameter via the cover grammar") {
		auto& expr = parse_expression("(a = 1) => a;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 1);
		REQUIRE(arrow.parameters()[0]->initializer() != nullptr);
	}

	SECTION("(a = 1) without arrow stays an assignment expression") {
		auto& expr = parse_expression("(a = 1);");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		REQUIRE(paren.expression().expression_kind() ==
				expression_node::kind::assignment);
	}

	SECTION("return type annotation") {
		auto& expr = parse_expression("(x): number => x;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.return_type() != nullptr);
	}

	SECTION("arrows nest rightward") {
		auto& expr = parse_expression("a => b => a;");
		auto& outer = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(outer.body().node_kind() ==
				tscc::parse::ast::ast_node::kind::expression);
		auto& body =
			static_cast<const expression_node&>(outer.body());
		REQUIRE(body.expression_kind() ==
				expression_node::kind::arrow_function);
	}

	SECTION("optional parameter without annotation") {
		auto& expr = parse_expression("(a?, b) => b;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters()[0]->is_optional());
	}

	SECTION("ternary over parenthesized condition still parses") {
		auto& expr = parse_expression("a ? (b) : c;");
		REQUIRE(expr.expression_kind() == expression_node::kind::conditional);
	}
}

TEST_CASE("computed names and object literal members", "[parser][expression]") {
	SECTION("computed name over a general expression in a type literal") {
		auto r = test_utils::parse_source(
			"type T = { [prefix + \"x\"]: string };");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("computed names in object literals") {
		auto& expr = parse_expression("({ [key]: 1, [obj.tag]: 2 });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members().size() == 2);
		REQUIRE(obj.members()[0].name->is_computed());
		REQUIRE(obj.members()[1].name->is_computed());
	}

	SECTION("object literal methods") {
		auto& expr = parse_expression(
			"({ run(a: number): void { work(a); }, *gen() { }, "
			"async fetchIt() { } });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members().size() == 3);
		REQUIRE(obj.members()[0].member != nullptr);
		REQUIRE(obj.members()[0].member->member_kind() ==
				tscc::parse::ast::class_member_node::kind::method);
		auto& gen = static_cast<const tscc::parse::ast::class_method_node&>(
			*obj.members()[1].member);
		REQUIRE(gen.asterisk());
		auto& fetched = static_cast<const tscc::parse::ast::class_method_node&>(
			*obj.members()[2].member);
		REQUIRE(fetched.modifiers().size() == 1);
	}

	SECTION("object literal accessors") {
		auto& expr = parse_expression(
			"({ get value() { return 1; }, set value(v) { } });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members().size() == 2);
		REQUIRE(obj.members()[0].member->member_kind() ==
				tscc::parse::ast::class_member_node::kind::accessor);
	}

	SECTION("members named get, set, and async") {
		auto& expr = parse_expression("({ get: 1, set: 2, async: 3 });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members().size() == 3);
		REQUIRE(obj.members()[0].value != nullptr);
	}

	SECTION("shorthand cover initializer") {
		auto& expr = parse_expression("({ a = 1 });");
		auto& paren =
			static_cast<const tscc::parse::ast::paren_expression_node&>(expr);
		auto& obj = static_cast<
			const tscc::parse::ast::object_literal_expression_node&>(
			paren.expression());
		REQUIRE(obj.members()[0].initializer != nullptr);
	}

	SECTION("object literal method requires a body") {
		REQUIRE_THROWS_AS(test_utils::parse_source("({ f(); });"),
						  tscc::parse::expected_token);
	}

	SECTION("class computed accessor names") {
		auto r = test_utils::parse_source(
			"class C { get [Symbol.toStringTag]() { return \"C\"; } }");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("class computed name over a call expression") {
		auto r = test_utils::parse_source(
			"class C { [make(\"key\")]: number = 1; }");
		REQUIRE(r.root->children().size() == 1);
	}
}

#include <tscparse/ast/binding_pattern.hpp>
#include <tscparse/error/destructuring_pattern_expected.hpp>

TEST_CASE("destructuring arrow parameters", "[parser][expression][destructuring]") {
	using tscc::parse::ast::binding_pattern;

	static const auto& parse_arrow =
		[](const std::string& input)
		-> const tscc::parse::ast::arrow_function_expression_node& {
		auto& expr = parse_expression(input);
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::arrow_function);
		return static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
	};

	SECTION("object pattern parameter") {
		auto& arrow = parse_arrow("({a, b}) => a;");
		REQUIRE(arrow.parameters().size() == 1);
		auto* pattern = arrow.parameters()[0]->pattern();
		REQUIRE(pattern != nullptr);
		REQUIRE(pattern->pattern_kind() == binding_pattern::kind::object);
		REQUIRE(pattern->elements().size() == 2);
		REQUIRE(pattern->parent() == arrow.parameters()[0].get());
	}

	SECTION("array pattern parameter") {
		auto& arrow = parse_arrow("([x, , y]) => x;");
		auto* pattern = arrow.parameters()[0]->pattern();
		REQUIRE(pattern != nullptr);
		REQUIRE(pattern->pattern_kind() == binding_pattern::kind::array);
		REQUIRE(pattern->elements().size() == 3);
		REQUIRE_FALSE(pattern->elements()[1].target.has_value());
	}

	SECTION("cover defaults re-read into the pattern") {
		auto& arrow = parse_arrow("({a = 1, b: c = 2}) => a;");
		auto* pattern = arrow.parameters()[0]->pattern();
		REQUIRE(pattern != nullptr);
		REQUIRE(pattern->elements()[0].initializer != nullptr);
		REQUIRE(pattern->elements()[0].initializer->parent() == pattern);
		auto& renamed = pattern->elements()[1];
		REQUIRE(renamed.name.has_value());
		REQUIRE(renamed.target->identifier()->to_string() == "c");
		REQUIRE(renamed.initializer != nullptr);
	}

	SECTION("whole-pattern default") {
		auto& arrow = parse_arrow("({a} = {}) => a;");
		auto& param = *arrow.parameters()[0];
		REQUIRE(param.pattern() != nullptr);
		REQUIRE(param.initializer() != nullptr);
	}

	SECTION("nested patterns and rest") {
		auto& arrow = parse_arrow("({a: {b}, ...r}) => b;");
		auto* pattern = arrow.parameters()[0]->pattern();
		REQUIRE_FALSE(pattern->elements()[0].target->is_identifier());
		REQUIRE(pattern->elements()[0].target->pattern()->parent() == pattern);
		REQUIRE(pattern->elements()[1].ellipsis);
	}

	SECTION("annotated pattern commits the arrow at the colon") {
		auto& arrow = parse_arrow("({a, b}: T) => a;");
		auto& param = *arrow.parameters()[0];
		REQUIRE(param.pattern() != nullptr);
		REQUIRE(param.type() != nullptr);
	}

	SECTION("annotated pattern with default and second parameter") {
		auto& arrow = parse_arrow("([x]: number[] = [], y) => x;");
		REQUIRE(arrow.parameters().size() == 2);
		REQUIRE(arrow.parameters()[0]->pattern() != nullptr);
		REQUIRE(arrow.parameters()[0]->type() != nullptr);
		REQUIRE(arrow.parameters()[0]->initializer() != nullptr);
	}

	SECTION("async arrow with pattern and rest pattern") {
		auto& arrow = parse_arrow("async ({a}, ...[b]) => a;");
		REQUIRE(arrow.parameters().size() == 2);
		REQUIRE(arrow.parameters()[0]->pattern() != nullptr);
		REQUIRE(arrow.parameters()[1]->is_rest());
		REQUIRE(arrow.parameters()[1]->pattern() != nullptr);
	}

	SECTION("plain literals stay expressions") {
		auto& expr = parse_expression("({a: 1});");
		REQUIRE(expr.expression_kind() == expression_node::kind::paren);
	}

	SECTION("a method makes the head unconvertible (TS1005)") {
		REQUIRE_THROWS_AS(test_utils::parse_source("({a(){}}) => 1;"),
						  tscc::parse::expected_token);
	}

	SECTION("a non-pattern item is TS1005 at the arrow") {
		REQUIRE_THROWS_AS(test_utils::parse_source("(1) => 1;"),
						  tscc::parse::expected_token);
	}

	SECTION("rest not last survives the re-read as TS2462") {
		REQUIRE_THROWS_AS(test_utils::parse_source("([...a, b]) => a;"),
						  tscc::parse::rest_element_must_be_last);
	}
}

#include <tscparse/ast/expression/yield_expression_node.hpp>
#include <tscparse/error/expression_precedence_errors.hpp>
#include <tscparse/error/invalid_meta_property.hpp>
#include <tscparse/error/trailing_comma_not_allowed.hpp>

TEST_CASE("meta-properties and dynamic import",
		  "[parser][expression][meta]") {
	SECTION("new.target parses inside a function") {
		REQUIRE_NOTHROW(test_utils::parse_source(
			"function f() { return new.target; }"));
	}

	SECTION("new.anything-else is TS17012") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const y = new.foo;"),
						  tscc::parse::invalid_meta_property);
	}

	SECTION("import.meta is a meta-property expression") {
		auto& expr = parse_expression("import.meta;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::meta_property);
		auto& meta =
			static_cast<const tscc::parse::ast::meta_property_node&>(expr);
		REQUIRE(meta.name()->to_string() == "meta");
	}

	SECTION("import.anything-else is TS17012") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const z = import.foo;"),
						  tscc::parse::invalid_meta_property);
	}

	SECTION("dynamic import call with chained member access") {
		auto& expr = parse_expression("import(\"m\", opts).then(go);");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
	}

	SECTION("brand checks parse as identifier expressions") {
		REQUIRE_NOTHROW(test_utils::parse_source(
			"class C { #x = 1; has(o: any) { return #x in o; } }"));
	}
}

TEST_CASE("expression grammar gates", "[parser][expression][gates]") {
	SECTION("mixing ?? with || is TS5076 in both orders") {
		REQUIRE_THROWS_AS(test_utils::parse_source("a ?? b || c;"),
						  tscc::parse::nullish_cannot_be_mixed);
		REQUIRE_THROWS_AS(test_utils::parse_source("a || b ?? c;"),
						  tscc::parse::nullish_cannot_be_mixed);
		REQUIRE_THROWS_AS(test_utils::parse_source("a ?? b && c;"),
						  tscc::parse::nullish_cannot_be_mixed);
		REQUIRE_NOTHROW(test_utils::parse_source("(a ?? b) || c;"));
		REQUIRE_NOTHROW(test_utils::parse_source("a ?? (b || c);"));
	}

	SECTION("unary operand under ** is TS17006") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const c = -a ** b;"),
			tscc::parse::unary_not_allowed_in_exponentiation);
		REQUIRE_NOTHROW(test_utils::parse_source("const c = (-a) ** b;"));
		REQUIRE_NOTHROW(test_utils::parse_source("const c = a ** -b;"));
	}
}

#include <tscparse/ast/expression/type_assertion_expression_node.hpp>

TEST_CASE("call type arguments and instantiation expressions",
		  "[parser][expression][speculation]") {
	SECTION("explicit call type arguments") {
		auto& expr = parse_expression("f<string>(x);");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
		auto& call =
			static_cast<const tscc::parse::ast::call_expression_node&>(expr);
		REQUIRE(call.callee().expression_kind() ==
				expression_node::kind::instantiation);
		auto& inst = static_cast<
			const tscc::parse::ast::instantiation_expression_node&>(
			call.callee());
		REQUIRE(inst.type_arguments().size() == 1);
	}

	SECTION("multiple type arguments on new") {
		auto& expr = parse_expression("new Map<string, number>();");
		REQUIRE(expr.expression_kind() == expression_node::kind::new_expr);
	}

	SECTION("comparisons roll back") {
		auto& expr = parse_expression("a < b;");
		REQUIRE(expr.expression_kind() == expression_node::kind::binary);
		auto& chain = parse_expression("a < b > c;");
		REQUIRE(chain.expression_kind() == expression_node::kind::binary);
	}

	SECTION("comparison against a call rolls back") {
		auto& expr = parse_expression("count < loadLimit(config);");
		REQUIRE(expr.expression_kind() == expression_node::kind::binary);
	}

	SECTION("a < b > (c) resolves as a call, matching Microsoft") {
		auto& expr = parse_expression("a < b > (c);");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
	}

	SECTION("bare instantiation expression") {
		auto& expr = parse_expression("f<T>;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::instantiation);
	}

	SECTION("tagged template with type arguments") {
		auto& expr = parse_expression("tag<T>`body`;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::tagged_template);
	}

	SECTION("chain continues after the call") {
		auto& expr = parse_expression("f<T>(x).then(go);");
		REQUIRE(expr.expression_kind() == expression_node::kind::call);
	}

	SECTION("for-loop conditions are unaffected") {
		REQUIRE_NOTHROW(test_utils::parse_source(
			"for (let i = 0; i < n; i++) { use(i); }"));
	}
}

TEST_CASE("angle assertions and generic arrows",
		  "[parser][expression][speculation]") {
	SECTION("angle type assertion") {
		auto& expr = parse_expression("<string>value;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::type_assertion);
		auto& assertion = static_cast<
			const tscc::parse::ast::type_assertion_expression_node&>(expr);
		REQUIRE(assertion.is_angle_assertion());
		REQUIRE(assertion.type() != nullptr);
	}

	SECTION("assertion of a parenthesized expression") {
		auto& expr = parse_expression("<T>(value);");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::type_assertion);
	}

	SECTION("assertion binds at unary level") {
		auto& expr = parse_expression("<number>a + b;");
		REQUIRE(expr.expression_kind() == expression_node::kind::binary);
	}

	SECTION("generic arrow function") {
		auto& expr = parse_expression("<T>(x: T) => x;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::arrow_function);
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.type_parameters().size() == 1);
		REQUIRE(arrow.parameters().size() == 1);
	}

	SECTION("generic arrow with constraint and default") {
		auto& expr = parse_expression(
			"<T extends object, U = T>(a: T, b: U) => a;");
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.type_parameters().size() == 2);
	}
}

TEST_CASE("microsoft try-parse equivalences", "[parser][expression][speculation]") {
	SECTION("ternary true-branch arrow with return type, like Microsoft") {
		auto& expr = parse_expression("c ? (x): T => e : other;");
		REQUIRE(expr.expression_kind() == expression_node::kind::conditional);
		auto& cond = static_cast<
			const tscc::parse::ast::conditional_expression_node&>(expr);
		REQUIRE(cond.when_true().expression_kind() ==
				expression_node::kind::arrow_function);
		REQUIRE(cond.when_false().expression_kind() ==
				expression_node::kind::identifier);
	}

	SECTION("nested speculation: call type arguments inside a generic arrow head") {
		auto& expr = parse_expression("<T,>(v = f<number>(1)) => v;");
		REQUIRE(expr.expression_kind() ==
				expression_node::kind::arrow_function);
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(expr);
		REQUIRE(arrow.parameters().size() == 1);
		REQUIRE(arrow.parameters()[0]->initializer() != nullptr);
		// The default is a call — NOT a comparison chain.
		REQUIRE(arrow.parameters()[0]->initializer()->expression_kind() ==
				expression_node::kind::call);
	}

	SECTION("trailing comma in call type arguments keeps the call and is TS1009") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const g = f<number,>(1);"),
						  tscc::parse::trailing_comma_not_allowed);
	}
}
