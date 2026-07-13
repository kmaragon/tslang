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
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/export_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/interface_token.hpp>
#include <tsclex/tokens/number_token.hpp>
#include <tsclex/tokens/string_token.hpp>
#include <tscparse/ast/declare_module_node.hpp>
#include <tscparse/ast/interface_node.hpp>
#include <tscparse/ast/namespace_node.hpp>
#include <tscparse/ast/type/accessor_signature_node.hpp>
#include <tscparse/ast/type/call_signature_node.hpp>
#include <tscparse/ast/type/construct_signature_node.hpp>
#include <tscparse/ast/type/index_signature_node.hpp>
#include <tscparse/ast/type/method_signature_node.hpp>
#include <tscparse/ast/type/type_predicate_node.hpp>
#include <tscparse/ast/type/type_reference_node.hpp>
#include <tscparse/ast/type/keyword_type_node.hpp>
#include <tscparse/ast/type/property_signature_node.hpp>
#include <tscparse/error/declare_in_ambient_context.hpp>
#include <tscparse/error/expected_token.hpp>
#include <tscparse/error/extends_clause_already_seen.hpp>
#include <tscparse/error/modifier_already_seen.hpp>
#include <tscparse/error/modifier_cannot_appear_on_type_member.hpp>
#include <tscparse/error/property_or_signature_expected.hpp>
#include <tscparse/error/interface_cannot_have_implements.hpp>
#include <tscparse/error/unexpected_end_of_text.hpp>
#include "test_helpers.hpp"

static const tscc::parse::ast::interface_node& parse_interface(
	const std::string& input) {
	return test_utils::parse_node<tscc::parse::ast::interface_node>(input);
}

TEST_CASE("interface", "[parser][interface]") {
	using namespace tscc::parse::ast;

	SECTION("empty interface") {
		auto& node = parse_interface("interface I {}");

		REQUIRE(node.declare_keyword() == nullptr);
		REQUIRE(!node.ambient());
		REQUIRE(node.export_keyword() == nullptr);
		REQUIRE(node.keyword() != nullptr);
		REQUIRE(node.keyword()->is<tscc::lex::tokens::interface_token>());
		REQUIRE(node.keyword()->location().line() == 0);
		REQUIRE(node.keyword()->location().column() == 0);
		REQUIRE(node.name());
		REQUIRE(node.name()->is<tscc::lex::tokens::identifier_token>());
		REQUIRE(node.name().value() == "I");
		REQUIRE(node.type_parameters().empty());
		REQUIRE(node.extends_keyword() == nullptr);
		REQUIRE(node.heritage().empty());
		REQUIRE(node.body().members().empty());
	}

	SECTION("members") {
		SECTION("property signatures") {
			auto& node = parse_interface(
				"interface Point { x: number; y: number; }");

			REQUIRE(node.name().value() == "Point");
			REQUIRE(node.body().members().size() == 2);

			auto* x = dynamic_cast<const property_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(x != nullptr);
			REQUIRE(!x->name().is_computed());
			REQUIRE(x->name().token().is<tscc::lex::tokens::identifier_token>());

			auto* x_t = dynamic_cast<const keyword_type_node*>(x->type());
			REQUIRE(x_t != nullptr);
			REQUIRE(x_t->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("optional and readonly properties") {
			auto& node = parse_interface(
				"interface I { readonly a: string; b?: number; }");

			REQUIRE(node.body().members().size() == 2);

			auto* a = dynamic_cast<const property_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(a != nullptr);
			REQUIRE(a->readonly_keyword() != nullptr);

			auto* b = dynamic_cast<const property_signature_node*>(
				node.body().members()[1].get());
			REQUIRE(b != nullptr);
			REQUIRE(b->question_mark() != nullptr);
		}

		SECTION("index signature") {
			auto& node = parse_interface(
				"interface I { [key: string]: number; }");

			REQUIRE(node.body().members().size() == 1);

			auto* idx = dynamic_cast<const index_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(idx != nullptr);
		}

		SECTION("newline-separated members") {
			auto& node = parse_interface(
				"interface I {\n  a: string\n  b: number\n}");
			REQUIRE(node.body().members().size() == 2);
		}

		SECTION("call, construct, method, and accessor signatures") {
			auto& node = parse_interface(
				"interface I {\n"
				"  (x: number): string\n"
				"  new (): I\n"
				"  f?<U>(x: U): U\n"
				"  get size(): number\n"
				"  set size(v: number)\n"
				"}");
			REQUIRE(node.body().members().size() == 5);

			auto* call = dynamic_cast<const call_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(call != nullptr);

			auto* ctor = dynamic_cast<const construct_signature_node*>(
				node.body().members()[1].get());
			REQUIRE(ctor != nullptr);

			auto* method = dynamic_cast<const method_signature_node*>(
				node.body().members()[2].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->is_optional());
			REQUIRE(method->type_parameters().size() == 1);

			auto* getter = dynamic_cast<const accessor_signature_node*>(
				node.body().members()[3].get());
			REQUIRE(getter != nullptr);
			REQUIRE(getter->is_getter());

			auto* setter = dynamic_cast<const accessor_signature_node*>(
				node.body().members()[4].get());
			REQUIRE(setter != nullptr);
			REQUIRE(!setter->is_getter());
		}

		SECTION("keyword property names") {
			auto& node = parse_interface(
				"interface I { type: string; if: number; new: boolean; "
				"get: string; readonly: number; public: string }");
			REQUIRE(node.body().members().size() == 6);
		}

		SECTION("keyword accessor names") {
			auto& node = parse_interface(
				"interface I { get type(): string }");

			auto* acc = dynamic_cast<const accessor_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(acc != nullptr);
			REQUIRE(acc->is_getter());
		}

		SECTION("type predicate returns") {
			auto& node = parse_interface(
				"interface I {\n"
				"  isFoo(): this is I\n"
				"  check(x: unknown): x is string\n"
				"  assertBar(x: unknown): asserts x is string\n"
				"  assertFoo(x: unknown): asserts x\n"
				"}");
			REQUIRE(node.body().members().size() == 4);

			auto* is_foo = dynamic_cast<const method_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(is_foo != nullptr);

			auto* this_pred = dynamic_cast<const type_predicate_node*>(
				is_foo->return_type());
			REQUIRE(this_pred != nullptr);
			REQUIRE(this_pred->is_this());
			REQUIRE(!this_pred->is_assertion());
			REQUIRE(this_pred->type() != nullptr);

			auto* check = dynamic_cast<const method_signature_node*>(
				node.body().members()[1].get());
			REQUIRE(check != nullptr);

			auto* x_pred = dynamic_cast<const type_predicate_node*>(
				check->return_type());
			REQUIRE(x_pred != nullptr);
			REQUIRE(!x_pred->is_this());
			REQUIRE(x_pred->parameter_name()
						.is<tscc::lex::tokens::identifier_token>());

			auto* assert_bar = dynamic_cast<const method_signature_node*>(
				node.body().members()[2].get());
			REQUIRE(assert_bar != nullptr);

			auto* asserts_pred = dynamic_cast<const type_predicate_node*>(
				assert_bar->return_type());
			REQUIRE(asserts_pred != nullptr);
			REQUIRE(asserts_pred->is_assertion());
			REQUIRE(asserts_pred->type() != nullptr);

			auto* assert_foo = dynamic_cast<const method_signature_node*>(
				node.body().members()[3].get());
			REQUIRE(assert_foo != nullptr);

			auto* bare = dynamic_cast<const type_predicate_node*>(
				assert_foo->return_type());
			REQUIRE(bare != nullptr);
			REQUIRE(bare->is_assertion());
			REQUIRE(bare->type() == nullptr);
		}

		SECTION("predicate in function type parameter") {
			auto& node = parse_interface(
				"interface I { filter(pred: (x: unknown) => x is string): "
				"string[] }");
			REQUIRE(node.body().members().size() == 1);
		}

		SECTION("asserts as a plain return type name") {
			auto& node = parse_interface("interface I { ret(): asserts }");

			auto* method = dynamic_cast<const method_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(method != nullptr);

			auto* ref = dynamic_cast<const type_reference_node*>(
				method->return_type());
			REQUIRE(ref != nullptr);
		}

		SECTION("computed property and method names") {
			auto& node = parse_interface(
				"interface I {\n"
				"  [Symbol.iterator](): string\n"
				"  [Symbol.toStringTag]: string\n"
				"  readonly [Symbol.species]?: Function\n"
				"}");
			REQUIRE(node.body().members().size() == 3);

			auto* method = dynamic_cast<const method_signature_node*>(
				node.body().members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->name().is_computed());

			auto* prop = dynamic_cast<const property_signature_node*>(
				node.body().members()[1].get());
			REQUIRE(prop != nullptr);
			REQUIRE(prop->name().is_computed());

			auto* species = dynamic_cast<const property_signature_node*>(
				node.body().members()[2].get());
			REQUIRE(species != nullptr);
			REQUIRE(species->readonly_keyword() != nullptr);
			REQUIRE(species->question_mark() != nullptr);
		}
	}

	SECTION("type parameters") {
		SECTION("single parameter") {
			auto& node = parse_interface("interface Box<T> { value: T; }");

			REQUIRE(node.name().value() == "Box");
			REQUIRE(node.type_parameters().size() == 1);
			REQUIRE(node.type_parameters()[0]->name().value() == "T");
		}

		SECTION("constrained and defaulted parameters") {
			auto& node = parse_interface(
				"interface I<T extends string, U = number> {}");

			REQUIRE(node.type_parameters().size() == 2);
			REQUIRE(node.type_parameters()[0]->constraint() != nullptr);
			REQUIRE(node.type_parameters()[1]->default_type() != nullptr);
		}
	}

	SECTION("heritage") {
		SECTION("single extends") {
			auto& node = parse_interface("interface I extends A {}");

			REQUIRE(node.extends_keyword() != nullptr);
			REQUIRE(node.extends_keyword()
						->is<tscc::lex::tokens::extends_token>());
			REQUIRE(node.heritage().size() == 1);
			REQUIRE(node.heritage()[0]->name().size() == 1);
			REQUIRE(node.heritage()[0]->name()[0].value() == "A");
		}

		SECTION("multiple extends") {
			auto& node = parse_interface("interface I extends A, B, C {}");

			REQUIRE(node.heritage().size() == 3);
			REQUIRE(node.heritage()[0]->name()[0].value() == "A");
			REQUIRE(node.heritage()[1]->name()[0].value() == "B");
			REQUIRE(node.heritage()[2]->name()[0].value() == "C");
		}

		SECTION("qualified and generic heritage") {
			auto& node = parse_interface(
				"interface I extends A.B, Map<string, number> {}");

			REQUIRE(node.heritage().size() == 2);
			REQUIRE(node.heritage()[0]->name().size() == 2);
			REQUIRE(node.heritage()[1]->name()[0].value() == "Map");
			REQUIRE(node.heritage()[1]->type_arguments().size() == 2);
		}

		SECTION("heritage with type parameters") {
			auto& node = parse_interface(
				"interface I<T> extends Base<T> { extra: T; }");

			REQUIRE(node.type_parameters().size() == 1);
			REQUIRE(node.heritage().size() == 1);
			REQUIRE(node.heritage()[0]->type_arguments().size() == 1);
			REQUIRE(node.body().members().size() == 1);
		}
	}

	SECTION("declare interface") {
		auto& node = parse_interface("declare interface I { a: string; }");

		REQUIRE(node.declare_keyword() != nullptr);
		REQUIRE(node.declare_keyword()
					->is<tscc::lex::tokens::declare_token>());
		REQUIRE(node.ambient());
		REQUIRE(node.name().value() == "I");
	}

	SECTION("export interface") {
		auto& node = parse_interface("export interface I {}");

		REQUIRE(node.export_keyword() != nullptr);
		REQUIRE(node.export_keyword()
					->is<tscc::lex::tokens::export_token>());
		REQUIRE(node.declare_keyword() == nullptr);
	}

	SECTION("export declare interface") {
		auto& node = parse_interface("export declare interface I {}");

		REQUIRE(node.export_keyword() != nullptr);
		REQUIRE(node.declare_keyword() != nullptr);
		REQUIRE(node.ambient());
	}

	SECTION("interface in namespace") {
		auto& ns = test_utils::parse_node<namespace_node>(
			"namespace N { interface I { a: string; } }");

		REQUIRE(ns.children().size() == 1);
		auto* iface = dynamic_cast<const interface_node*>(
			ns.children()[0].get());
		REQUIRE(iface != nullptr);
		REQUIRE(iface->name().value() == "I");
		REQUIRE(iface->parent() == &ns);
	}

	SECTION("interface in declare module") {
		auto& mod = test_utils::parse_node<declare_module_node>(
			"declare module \"m\" { export interface I {} }");

		REQUIRE(mod.children().size() == 1);
		auto* iface = dynamic_cast<const interface_node*>(
			mod.children()[0].get());
		REQUIRE(iface != nullptr);
		REQUIRE(iface->export_keyword() != nullptr);
	}

	SECTION("two interfaces in a row") {
		auto r = test_utils::parse_source(
			"interface A {}\ninterface B {}");
		REQUIRE(r.root->children().size() == 2);
	}

	SECTION("source locations") {
		auto& node = parse_interface("interface Foo {}");

		REQUIRE(node.name()->location().line() == 0);
		REQUIRE(node.name()->location().column() == 10);
	}

	SECTION("parse errors") {
		SECTION("missing name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface {}"),
				tscc::parse::expected_token);
		}

		SECTION("missing body") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I;"),
				tscc::parse::expected_token);
		}

		SECTION("implements clause") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I implements A {}"),
				tscc::parse::interface_cannot_have_implements);
		}

		SECTION("implements after extends") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I extends A implements B {}"),
				tscc::parse::interface_cannot_have_implements);
		}

		SECTION("duplicate extends clause") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I extends A extends B {}"),
				tscc::parse::extends_clause_already_seen);
		}

		SECTION("extends without entry") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I extends {}"),
				tscc::parse::expected_token);
		}

		SECTION("trailing comma in heritage") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I extends A, {}"),
				tscc::parse::expected_token);
		}

		SECTION("unclosed body") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I { a: string;"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("header at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("public modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { public x: string }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("private modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { private x: string }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("protected modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { protected x: string }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("static modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { static x: string }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("static modifier on index signature") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { static [k: string]: number }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("abstract modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { abstract f(): void }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("async modifier on member") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { async f(): void }"),
				tscc::parse::modifier_cannot_appear_on_type_member);
		}

		SECTION("duplicate readonly modifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { readonly readonly x: string }"),
				tscc::parse::modifier_already_seen);
		}

		SECTION("garbage in member position") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("interface I { + }"),
				tscc::parse::property_or_signature_expected);
		}

		SECTION("declare interface inside ambient context") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"declare module \"m\" { declare interface I {} }"),
				tscc::parse::declare_in_ambient_context);
		}
	}
}
