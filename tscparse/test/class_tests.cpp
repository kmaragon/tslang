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
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/static_token.hpp>
#include <tscparse/ast/class_node.hpp>
#include <tscparse/ast/expression/expression_node.hpp>
#include <tscparse/ast/expression/conditional_expression_node.hpp>
#include <tscparse/ast/statement/expression_statement_node.hpp>
#include <tscparse/error/expected_token.hpp>
#include "test_helpers.hpp"

using tscc::parse::ast::class_member_node;

static const tscc::parse::ast::class_node& parse_class(
	const std::string& input) {
	return test_utils::parse_node<tscc::parse::ast::class_node>(input);
}

TEST_CASE("class declarations", "[parser][class]") {
	SECTION("empty class") {
		auto& node = parse_class("class Empty { }");
		REQUIRE(node.name()->to_string() == "Empty");
		REQUIRE(node.members().empty());
		REQUIRE(node.extends_expression() == nullptr);
	}

	SECTION("heritage") {
		auto& node = parse_class(
			"class Sub extends Base implements A, B { }");
		REQUIRE(node.extends_expression() != nullptr);
		REQUIRE(node.implements().size() == 2);
	}

	SECTION("generic heritage") {
		auto& node = parse_class("class Box<T> extends Base<T> { }");
		REQUIRE(node.type_parameters().size() == 1);
		REQUIRE(node.extends_type_arguments().size() == 1);
	}

	SECTION("extends an arbitrary expression") {
		auto& node = parse_class("class Sub extends mixin(Base) { }");
		REQUIRE(node.extends_expression()->expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
	}

	SECTION("properties") {
		auto& node = parse_class(
			"class P { a: number = 1; readonly b?: string; c!: boolean; d; }");
		REQUIRE(node.members().size() == 4);
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::property);
		auto& a = static_cast<const tscc::parse::ast::class_property_node&>(
			*node.members()[0]);
		REQUIRE(a.type() != nullptr);
		REQUIRE(a.initializer() != nullptr);
		auto& b = static_cast<const tscc::parse::ast::class_property_node&>(
			*node.members()[1]);
		REQUIRE(b.modifiers().size() == 1);
		REQUIRE(b.question());
		auto& c = static_cast<const tscc::parse::ast::class_property_node&>(
			*node.members()[2]);
		REQUIRE(c.exclamation());
	}

	SECTION("property ASI across lines") {
		auto& node = parse_class("class P {\n a = 1\n b = 2\n }");
		REQUIRE(node.members().size() == 2);
	}

	SECTION("methods and constructor") {
		auto& node = parse_class(
			"class M { constructor(private x: number) { } "
			"add(d: number): number { return this.x + d; } }");
		REQUIRE(node.members().size() == 2);
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::constructor_kind);
		auto& ctor = static_cast<const tscc::parse::ast::class_method_node&>(
			*node.members()[0]);
		REQUIRE(ctor.parameters().size() == 1);
		REQUIRE(ctor.parameters()[0]->modifiers().size() == 1);
		REQUIRE(node.members()[1]->member_kind() ==
				class_member_node::kind::method);
		auto& method = static_cast<const tscc::parse::ast::class_method_node&>(
			*node.members()[1]);
		REQUIRE(method.body() != nullptr);
		REQUIRE(method.return_type() != nullptr);
	}

	SECTION("static and private members") {
		auto& node = parse_class(
			"class S { static count = 0; #secret: string = \"\"; "
			"static #instances = 0; }");
		REQUIRE(node.members().size() == 3);
		REQUIRE(node.members()[0]->modifiers().size() == 1);
	}

	SECTION("generator and generic methods") {
		auto& node = parse_class(
			"class G { *items(): number { } map<U>(f: U): U { } }");
		REQUIRE(node.members().size() == 2);
		auto& gen = static_cast<const tscc::parse::ast::class_method_node&>(
			*node.members()[0]);
		REQUIRE(gen.asterisk());
		auto& generic = static_cast<const tscc::parse::ast::class_method_node&>(
			*node.members()[1]);
		REQUIRE(generic.type_parameters().size() == 1);
	}

	SECTION("accessors") {
		auto& node = parse_class(
			"class A { get value(): number { return 1; } "
			"set value(v: number) { } }");
		REQUIRE(node.members().size() == 2);
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::accessor);
		auto& setter = static_cast<const tscc::parse::ast::class_accessor_node&>(
			*node.members()[1]);
		REQUIRE(setter.parameters().size() == 1);
	}

	SECTION("member simply named get") {
		auto& node = parse_class("class A { get = 1; set(): void { } }");
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::property);
		REQUIRE(node.members()[1]->member_kind() ==
				class_member_node::kind::method);
	}

	SECTION("member named like a modifier") {
		auto& node = parse_class("class A { static = 1; readonly(): void { } }");
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::property);
		REQUIRE(node.members()[1]->member_kind() ==
				class_member_node::kind::method);
	}

	SECTION("static block") {
		auto& node = parse_class("class B { static { init(); } }");
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::static_block);
	}

	SECTION("index signature member") {
		auto& node = parse_class("class I { [key: string]: unknown; }");
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::index_signature_member);
	}

	SECTION("computed member names") {
		auto& node = parse_class(
			"class C { [Symbol.iterator](): void { } [\"lit\"] = 1; }");
		REQUIRE(node.members().size() == 2);
		REQUIRE(node.members()[0]->member_kind() ==
				class_member_node::kind::method);
	}

	SECTION("overload signatures") {
		auto& node = parse_class(
			"class O { f(a: string): void; f(a: number): void; "
			"f(a: unknown): void { } }");
		REQUIRE(node.members().size() == 3);
	}

	SECTION("class expression") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"C = class { run() { } };");
		auto& assign = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(
			stmt.expression());
		REQUIRE(assign.value().expression_kind() ==
				tscc::parse::ast::expression_node::kind::class_expr);
	}

	SECTION("class statement inside a function body") {
		auto r = test_utils::parse_source(
			"function make() { class Local { } return Local; }");
		REQUIRE(r.root->children().size() == 1);
	}
}

#include <tscparse/error/decorators_are_not_valid_here.hpp>

TEST_CASE("decorators", "[parser][class][decorators]") {
	SECTION("class decorators in every form") {
		auto& node = parse_class(
			"@sealed @injectable() @(x => x) class Widget { }");
		REQUIRE(node.decorators().size() == 3);
		REQUIRE(node.decorators()[0].expression->expression_kind() ==
				tscc::parse::ast::expression_node::kind::identifier);
		REQUIRE(node.decorators()[1].expression->expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
		REQUIRE(node.decorators()[0].expression->parent() == &node);
	}

	SECTION("decorators before and after export") {
		auto& before = parse_class("@dec export class A { }");
		REQUIRE(before.decorators().size() == 1);
		REQUIRE(before.export_keyword() != nullptr);
		auto& after = parse_class("export @dec class B { }");
		REQUIRE(after.decorators().size() == 1);
		REQUIRE(after.export_keyword() != nullptr);
	}

	SECTION("decorated abstract class") {
		auto& node = parse_class("@dec abstract class C { }");
		REQUIRE(node.decorators().size() == 1);
		REQUIRE(node.abstract_keyword());
	}

	SECTION("member and parameter decorators") {
		auto& node = parse_class(
			"@dec class D {\n"
			"  @observable x = 1;\n"
			"  @log static m(@inject() p: number): void { }\n"
			"  @memo get a(): number { return 1; }\n"
			"  constructor(@inject readonly q: string) { }\n"
			"}");
		REQUIRE(node.members().size() == 4);
		REQUIRE(node.members()[0]->decorators().size() == 1);
		REQUIRE(node.members()[1]->decorators().size() == 1);
		auto& method = *node.members()[1];
		REQUIRE(method.member_kind() ==
				tscc::parse::ast::class_member_node::kind::method);
		REQUIRE(node.members()[2]->decorators().size() == 1);
		REQUIRE(node.members()[2]->member_kind() ==
				tscc::parse::ast::class_member_node::kind::accessor);
	}

	SECTION("decorated class expression") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"(@dec class { });");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::paren);
	}

	SECTION("decorating a non-class is TS1206") {
		REQUIRE_THROWS_AS(test_utils::parse_source("@dec function f() { }"),
						  tscc::parse::decorators_are_not_valid_here);
		REQUIRE_THROWS_AS(
			test_utils::parse_source("@dec export const x = 1;"),
			tscc::parse::decorators_are_not_valid_here);
	}
}
