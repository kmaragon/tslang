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
#include <tsclex/tokens/any_token.hpp>
#include <tsclex/tokens/assert_token.hpp>
#include <tsclex/tokens/bigint_token.hpp>
#include <tsclex/tokens/boolean_token.hpp>
#include <tsclex/tokens/constant_value_token.hpp>
#include <tsclex/tokens/declare_token.hpp>
#include <tsclex/tokens/extends_token.hpp>
#include <tsclex/tokens/false_token.hpp>
#include <tsclex/tokens/identifier_token.hpp>
#include <tsclex/tokens/infer_token.hpp>
#include <tsclex/tokens/import_token.hpp>
#include <tsclex/tokens/keyof_token.hpp>
#include <tsclex/tokens/minus_token.hpp>
#include <tsclex/tokens/never_token.hpp>
#include <tsclex/tokens/null_token.hpp>
#include <tsclex/tokens/number_token.hpp>
#include <tsclex/tokens/object_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/string_token.hpp>
#include <tsclex/tokens/symbol_token.hpp>
#include <tsclex/tokens/this_token.hpp>
#include <tsclex/tokens/true_token.hpp>
#include <tsclex/tokens/type_token.hpp>
#include <tsclex/tokens/typeof_token.hpp>
#include <tsclex/tokens/undefined_token.hpp>
#include <tsclex/tokens/unique_token.hpp>
#include <tsclex/tokens/unknown_token.hpp>
#include <tsclex/tokens/void_token.hpp>
#include <tsclex/tokens/with_token.hpp>
#include <tscparse/ast/type_node.hpp>
#include <tscparse/ast/expression/member_access_expression_node.hpp>
#include <tscparse/ast/type/keyword_type_node.hpp>
#include <tscparse/ast/type/literal_type_node.hpp>
#include <tscparse/ast/type/accessor_signature_node.hpp>
#include <tscparse/ast/type/array_type_node.hpp>
#include <tscparse/ast/type/call_signature_node.hpp>
#include <tscparse/ast/type/construct_signature_node.hpp>
#include <tscparse/ast/type/method_signature_node.hpp>
#include <tscparse/ast/type/union_type_node.hpp>
#include <tscparse/ast/type/intersection_type_node.hpp>

#include <tscparse/ast/type/import_type_node.hpp>
#include <tscparse/ast/type/indexed_access_type_node.hpp>
#include <tscparse/ast/type/mapped_type_node.hpp>
#include <tscparse/ast/type/template_literal_type_node.hpp>
#include <tscparse/ast/type/conditional_type_node.hpp>
#include <tscparse/ast/type/constructor_type_node.hpp>
#include <tscparse/ast/type/function_type_node.hpp>
#include <tscparse/ast/type/index_signature_node.hpp>
#include <tscparse/ast/type/infer_type_node.hpp>
#include <tscparse/ast/type/object_type_node.hpp>
#include <tscparse/ast/type/property_signature_node.hpp>
#include <tscparse/ast/type/this_type_node.hpp>
#include <tscparse/ast/type/tuple_element_node.hpp>
#include <tscparse/ast/type/tuple_type_node.hpp>
#include <tscparse/ast/type/type_operator_node.hpp>
#include <tscparse/ast/type/type_query_node.hpp>
#include <tscparse/ast/type/type_reference_node.hpp>
#include <tscparse/ast/namespace_node.hpp>
#include <tscparse/ast/declare_module_node.hpp>
#include <tscparse/error/constructor_type_must_be_parenthesized_in_intersection.hpp>
#include <tscparse/error/constructor_type_must_be_parenthesized_in_union.hpp>
#include <tscparse/error/declaration_or_statement_expected.hpp>
#include <tscparse/error/expected_token.hpp>
#include <tscparse/error/function_type_must_be_parenthesized_in_intersection.hpp>
#include <tscparse/error/function_type_must_be_parenthesized_in_union.hpp>
#include <tscparse/error/get_accessor_cannot_have_parameters.hpp>
#include <tscparse/error/computed_property_name_in_interface_must_be_literal.hpp>
#include <tscparse/error/identifier_expected.hpp>
#include <tscparse/error/infer_only_in_conditional_extends.hpp>
#include <tscparse/error/labeled_tuple_element_question_after_type.hpp>
#include <tscparse/error/mapped_type_may_not_declare_properties.hpp>
#include <tscparse/error/private_identifiers_cannot_be_used_as_parameters.hpp>
#include <tscparse/error/property_or_signature_expected.hpp>
#include <tscparse/error/private_identifiers_not_allowed_outside_class_bodies.hpp>
#include <tscparse/error/readonly_only_on_array_and_tuple_types.hpp>
#include <tscparse/error/readonly_only_on_property_or_index.hpp>
#include <tscparse/error/rest_element_type_must_be_array.hpp>
#include <tscparse/error/set_accessor_cannot_have_return_type.hpp>
#include <tscparse/error/set_accessor_must_have_one_parameter.hpp>
#include <tscparse/error/tuple_member_cannot_be_optional_and_rest.hpp>
#include <tscparse/error/unexpected_end_of_text.hpp>
#include <tscparse/error/import_assertions_deprecated.hpp>
#include "test_helpers.hpp"

static const tscc::parse::ast::type_node& parse_type_alias(
	const std::string& input) {
	return test_utils::parse_node<tscc::parse::ast::type_node>(input);
}

TEST_CASE("type alias", "[parser][type]") {
	SECTION("basic alias with keyword RHS") {
		SECTION("type Foo = string;") {
			auto& node = parse_type_alias("type Foo = string;");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.keyword()->location().line() == 0);
			REQUIRE(node.keyword()->location().column() == 0);
			REQUIRE(node.name());
			REQUIRE(node.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(node.name().value() == "Foo");
			REQUIRE(node.type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&node.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}
	}

	SECTION("ASI — no semicolon") {
		SECTION("type Foo = string") {
			auto& node = parse_type_alias("type Foo = string");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name());
			REQUIRE(node.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(node.name().value() == "Foo");
			REQUIRE(node.type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&node.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}
	}

	SECTION("keyword type RHS") {
		SECTION("type T = string;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = string;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = number;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = number;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = boolean;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = boolean;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::boolean_token>());
		}

		SECTION("type T = void;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = void;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::void_token>());
		}

		SECTION("type T = never;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = never;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::never_token>());
		}

		SECTION("type T = unknown;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = unknown;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::unknown_token>());
		}

		SECTION("type T = any;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = any;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::any_token>());
		}

		SECTION("type T = object;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = object;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::object_token>());
		}

		SECTION("type T = symbol;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = symbol;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::symbol_token>());
		}

		SECTION("type T = bigint;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = bigint;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::bigint_token>());
		}

		SECTION("type T = undefined;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = undefined;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::undefined_token>());
		}

		SECTION("type T = null;") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = null;").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::null_token>());
		}
	}

	SECTION("literal type RHS") {
		SECTION("type T = \"hello\";") {
			auto& node = parse_type_alias(R"(type T = "hello";)");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&node.type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() == nullptr);
			REQUIRE(lit->value_token()
						.is<tscc::lex::tokens::constant_value_token>());
		}

		SECTION("type T = 42;") {
			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&parse_type_alias("type T = 42;").type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() == nullptr);
			REQUIRE(lit->value_token()
						.is<tscc::lex::tokens::constant_value_token>());
		}

		SECTION("type T = true;") {
			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&parse_type_alias("type T = true;").type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() == nullptr);
			REQUIRE(lit->value_token().is<tscc::lex::tokens::true_token>());
		}

		SECTION("type T = false;") {
			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&parse_type_alias("type T = false;").type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() == nullptr);
			REQUIRE(lit->value_token().is<tscc::lex::tokens::false_token>());
		}

		SECTION("type T = -1;") {
			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&parse_type_alias("type T = -1;").type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() != nullptr);
			REQUIRE(lit->minus_token()->is<tscc::lex::tokens::minus_token>());
			REQUIRE(lit->value_token()
						.is<tscc::lex::tokens::constant_value_token>());
		}

		SECTION("type T = -0;") {
			auto* lit =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					&parse_type_alias("type T = -0;").type());
			REQUIRE(lit != nullptr);
			REQUIRE(lit->minus_token() != nullptr);
			REQUIRE(lit->minus_token()->is<tscc::lex::tokens::minus_token>());
			REQUIRE(lit->value_token()
						.is<tscc::lex::tokens::constant_value_token>());
		}
	}

	SECTION("this type RHS") {
		SECTION("type T = this;") {
			auto& node = parse_type_alias("type T = this;");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* th =
				dynamic_cast<const tscc::parse::ast::this_type_node*>(
					&node.type());
			REQUIRE(th != nullptr);
			REQUIRE(th->keyword().is<tscc::lex::tokens::this_token>());
		}
	}

	SECTION("type reference RHS") {
		SECTION("type T = Foo;") {
			auto& node = parse_type_alias("type T = Foo;");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[0].value() == "Foo");
			REQUIRE(ref->type_arguments().empty());
		}

		SECTION("type Bar = A.B.C;") {
			auto& node = parse_type_alias("type Bar = A.B.C;");

			REQUIRE(node.name().value() == "Bar");
			REQUIRE(node.type_parameters().empty());

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 3);
			REQUIRE(ref->name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[0].value() == "A");
			REQUIRE(ref->name()[1]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[1].value() == "B");
			REQUIRE(ref->name()[2]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[2].value() == "C");
			REQUIRE(ref->type_arguments().empty());
		}

		SECTION("type T = Map<string, number>;") {
			auto& node = parse_type_alias("type T = Map<string, number>;");

			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[0].value() == "Map");
			REQUIRE(ref->type_arguments().size() == 2);

			auto* arg0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					ref->type_arguments()[0].get());
			REQUIRE(arg0 != nullptr);
			REQUIRE(arg0->keyword().is<tscc::lex::tokens::string_token>());

			auto* arg1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					ref->type_arguments()[1].get());
			REQUIRE(arg1 != nullptr);
			REQUIRE(arg1->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = Array<number>;") {
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = Array<number>;").type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[0].value() == "Array");
			REQUIRE(ref->type_arguments().size() == 1);

			auto* arg =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					ref->type_arguments()[0].get());
			REQUIRE(arg != nullptr);
			REQUIRE(arg->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("ASI — type T = Foo") {
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = Foo").type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0].value() == "Foo");
			REQUIRE(ref->type_arguments().empty());
		}
	}

	SECTION("typeof query RHS") {
		SECTION("type T = typeof x;") {
			auto& node = parse_type_alias("type T = typeof x;");

			REQUIRE(node.name().value() == "T");

			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&node.type());
			REQUIRE(query != nullptr);
			REQUIRE(query->typeof_keyword()
						.is<tscc::lex::tokens::typeof_token>());
			REQUIRE(query->typeof_keyword().location().line() == 0);
			REQUIRE(query->typeof_keyword().location().column() == 9);
			REQUIRE(query->expr_name().size() == 1);
			REQUIRE(query->expr_name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(query->expr_name()[0].value() == "x");
			REQUIRE(query->type_arguments().empty());
		}

		SECTION("type T = typeof A.B.C;") {
			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&parse_type_alias("type T = typeof A.B.C;").type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 3);
			REQUIRE(query->expr_name()[0].value() == "A");
			REQUIRE(query->expr_name()[1].value() == "B");
			REQUIRE(query->expr_name()[2].value() == "C");
			REQUIRE(query->type_arguments().empty());
		}

		SECTION("type T = typeof X<string>;") {
			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&parse_type_alias("type T = typeof X<string>;").type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 1);
			REQUIRE(query->expr_name()[0].value() == "X");
			REQUIRE(query->type_arguments().size() == 1);

			auto* arg =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					query->type_arguments()[0].get());
			REQUIRE(arg != nullptr);
			REQUIRE(arg->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = typeof A.B<string, number>;") {
			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&parse_type_alias("type T = typeof A.B<string, number>;")
						 .type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 2);
			REQUIRE(query->expr_name()[0].value() == "A");
			REQUIRE(query->expr_name()[1].value() == "B");
			REQUIRE(query->type_arguments().size() == 2);

			auto* arg0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					query->type_arguments()[0].get());
			REQUIRE(arg0 != nullptr);
			REQUIRE(arg0->keyword().is<tscc::lex::tokens::string_token>());

			auto* arg1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					query->type_arguments()[1].get());
			REQUIRE(arg1 != nullptr);
			REQUIRE(arg1->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = typeof x[];") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = typeof x[];").type());
			REQUIRE(arr != nullptr);

			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&arr->element_type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 1);
			REQUIRE(query->expr_name()[0].value() == "x");
		}

		SECTION("type T = typeof a | typeof b;") {
			auto* u = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&parse_type_alias("type T = typeof a | typeof b;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* left =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					u->members()[0].get());
			REQUIRE(left != nullptr);
			REQUIRE(left->expr_name()[0].value() == "a");

			auto* right =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					u->members()[1].get());
			REQUIRE(right != nullptr);
			REQUIRE(right->expr_name()[0].value() == "b");
		}

		SECTION("contextual keyword as entity name") {
			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&parse_type_alias("type T = typeof from;").type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 1);
			REQUIRE(query->expr_name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(query->expr_name()[0].value() == "from");
		}

		SECTION("ASI — type T = typeof x") {
			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&parse_type_alias("type T = typeof x").type());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name().size() == 1);
			REQUIRE(query->expr_name()[0].value() == "x");
		}

		SECTION("typeof in type argument list") {
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = Array<typeof x>;").type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 1);

			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					ref->type_arguments()[0].get());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name()[0].value() == "x");
		}
	}

	SECTION("import type RHS") {
		SECTION("type T = import(\"./mod\");") {
			auto& node = parse_type_alias("type T = import(\"./mod\");");

			REQUIRE(node.name().value() == "T");

			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&node.type());
			REQUIRE(imp != nullptr);
			REQUIRE(!imp->is_type_of());
			REQUIRE(imp->typeof_keyword() == nullptr);
			REQUIRE(imp->import_keyword()
						.is<tscc::lex::tokens::import_token>());
			REQUIRE(imp->import_keyword().location().line() == 0);
			REQUIRE(imp->import_keyword().location().column() == 9);
			REQUIRE(imp->specifier().value() == "./mod");
			REQUIRE(imp->qualifier().empty());
			REQUIRE(imp->type_arguments().empty());
		}

		SECTION("type T = import(\"mod\").X;") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\").X;").type());
			REQUIRE(imp != nullptr);
			REQUIRE(!imp->is_type_of());
			REQUIRE(imp->specifier().value() == "mod");
			REQUIRE(imp->qualifier().size() == 1);
			REQUIRE(imp->qualifier()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(imp->qualifier()[0].value() == "X");
			REQUIRE(imp->type_arguments().empty());
		}

		SECTION("type T = import(\"mod\").A.B;") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\").A.B;")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->qualifier().size() == 2);
			REQUIRE(imp->qualifier()[0].value() == "A");
			REQUIRE(imp->qualifier()[1].value() == "B");
		}

		SECTION("type T = import(\"mod\").X<string>;") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\").X<string>;")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->qualifier().size() == 1);
			REQUIRE(imp->qualifier()[0].value() == "X");
			REQUIRE(imp->type_arguments().size() == 1);

			auto* arg =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					imp->type_arguments()[0].get());
			REQUIRE(arg != nullptr);
			REQUIRE(arg->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = typeof import(\"mod\");") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = typeof import(\"mod\");")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->is_type_of());
			REQUIRE(imp->typeof_keyword() != nullptr);
			REQUIRE(imp->typeof_keyword()
						->is<tscc::lex::tokens::typeof_token>());
			REQUIRE(imp->specifier().value() == "mod");
			REQUIRE(imp->qualifier().empty());
		}

		SECTION("type T = typeof import(\"mod\").X;") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = typeof import(\"mod\").X;")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->is_type_of());
			REQUIRE(imp->qualifier().size() == 1);
			REQUIRE(imp->qualifier()[0].value() == "X");
		}

		SECTION("import type with attributes") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\", { with: { "
									  "\"resolution-mode\": \"import\" } "
									  "}).X;")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->specifier().value() == "mod");
			REQUIRE(imp->attributes_keyword() != nullptr);
			REQUIRE(imp->attributes_keyword()
						->is<tscc::lex::tokens::with_token>());
			REQUIRE(imp->attributes().size() == 1);
			REQUIRE(imp->attributes()[0]
						.key()
						->is<tscc::lex::tokens::constant_value_token>());
			REQUIRE(imp->attributes()[0].key().value() == "resolution-mode");
			REQUIRE(imp->attributes()[0].value().value() == "import");
			REQUIRE(imp->qualifier().size() == 1);
			REQUIRE(imp->qualifier()[0].value() == "X");
		}

		SECTION("import type with legacy assert attributes is TS2880") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = import(\"mod\", { assert: { "
					"\"resolution-mode\": \"require\" } });"),
				tscc::parse::import_assertions_deprecated);
		}


		SECTION("import type attribute with identifier key") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\", { with: { "
									  "type: \"json\" } });")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->attributes().size() == 1);
			REQUIRE(imp->attributes()[0].key().value() == "type");
			REQUIRE(imp->attributes()[0]
						.key()
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(imp->attributes()[0].value().value() == "json");
		}

		SECTION("import type with empty attributes") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias(
						 "type T = import(\"mod\", { with: {} });")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->attributes_keyword() != nullptr);
			REQUIRE(imp->attributes().empty());
		}

		SECTION("type T = import(\"mod\")[];") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = import(\"mod\")[];").type());
			REQUIRE(arr != nullptr);

			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&arr->element_type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->specifier().value() == "mod");
		}

		SECTION("import type in union") {
			auto* u = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&parse_type_alias(
					 "type T = import(\"a\").X | import(\"b\").Y;")
					 .type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* left =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					u->members()[0].get());
			REQUIRE(left != nullptr);
			REQUIRE(left->specifier().value() == "a");

			auto* right =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					u->members()[1].get());
			REQUIRE(right != nullptr);
			REQUIRE(right->specifier().value() == "b");
		}

		SECTION("ASI — type T = import(\"mod\")") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = import(\"mod\")").type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->specifier().value() == "mod");
		}

		SECTION("ASI — type T = typeof import(\"mod\").X") {
			auto* imp =
				dynamic_cast<const tscc::parse::ast::import_type_node*>(
					&parse_type_alias("type T = typeof import(\"mod\").X")
						 .type());
			REQUIRE(imp != nullptr);
			REQUIRE(imp->is_type_of());
			REQUIRE(imp->qualifier().size() == 1);
		}
	}

	SECTION("type operator RHS") {
		using operator_kind =
			tscc::parse::ast::type_operator_node::operator_kind;

		SECTION("type T = keyof X;") {
			auto& node = parse_type_alias("type T = keyof X;");

			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&node.type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::keyof);
			REQUIRE(op->operator_token()
						.is<tscc::lex::tokens::keyof_token>());
			REQUIRE(op->operator_token().location().line() == 0);
			REQUIRE(op->operator_token().location().column() == 9);

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&op->operand());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name()[0].value() == "X");
		}

		SECTION("type T = keyof keyof X;") {
			auto* outer =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = keyof keyof X;").type());
			REQUIRE(outer != nullptr);
			REQUIRE(outer->op() == operator_kind::keyof);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&outer->operand());
			REQUIRE(inner != nullptr);
			REQUIRE(inner->op() == operator_kind::keyof);

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&inner->operand());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name()[0].value() == "X");
		}

		SECTION("type T = keyof typeof x;") {
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = keyof typeof x;").type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::keyof);

			auto* query =
				dynamic_cast<const tscc::parse::ast::type_query_node*>(
					&op->operand());
			REQUIRE(query != nullptr);
			REQUIRE(query->expr_name()[0].value() == "x");
		}

		SECTION("type T = keyof X[];") {
			// keyof binds looser than postfix `[]` — operand is X[].
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = keyof X[];").type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::keyof);

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&op->operand());
			REQUIRE(arr != nullptr);
		}

		SECTION("type T = readonly string[];") {
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = readonly string[];").type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::readonly_kind);
			REQUIRE(op->operator_token()
						.is<tscc::lex::tokens::readonly_token>());

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&op->operand());
			REQUIRE(arr != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&arr->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = readonly [string, number];") {
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = readonly [string, number];")
						 .type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::readonly_kind);

			auto* tuple =
				dynamic_cast<const tscc::parse::ast::tuple_type_node*>(
					&op->operand());
			REQUIRE(tuple != nullptr);
			REQUIRE(tuple->elements().size() == 2);
		}

		SECTION("type T = unique symbol;") {
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = unique symbol;").type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::unique);
			REQUIRE(op->operator_token()
						.is<tscc::lex::tokens::unique_token>());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&op->operand());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::symbol_token>());
		}

		SECTION("type T = keyof A | keyof B;") {
			auto* u = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&parse_type_alias("type T = keyof A | keyof B;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* left =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					u->members()[0].get());
			REQUIRE(left != nullptr);
			REQUIRE(left->op() == operator_kind::keyof);

			auto* right =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					u->members()[1].get());
			REQUIRE(right != nullptr);
			REQUIRE(right->op() == operator_kind::keyof);
		}

		SECTION("keyof in type argument list") {
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = Map<keyof X, string>;")
						 .type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 2);

			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					ref->type_arguments()[0].get());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::keyof);
		}

		SECTION("ASI — type T = keyof X") {
			auto* op =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&parse_type_alias("type T = keyof X").type());
			REQUIRE(op != nullptr);
			REQUIRE(op->op() == operator_kind::keyof);
		}
	}

	SECTION("conditional type RHS") {
		SECTION("type T = A extends B ? C : D;") {
			auto& node = parse_type_alias("type T = A extends B ? C : D;");

			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&node.type());
			REQUIRE(cond != nullptr);
			REQUIRE(cond->extends_keyword()
						.is<tscc::lex::tokens::extends_token>());

			auto* check =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&cond->check_type());
			REQUIRE(check != nullptr);
			REQUIRE(check->name()[0].value() == "A");

			auto* ext =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&cond->extends_type());
			REQUIRE(ext != nullptr);
			REQUIRE(ext->name()[0].value() == "B");

			auto* t =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&cond->true_type());
			REQUIRE(t != nullptr);
			REQUIRE(t->name()[0].value() == "C");

			auto* f =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&cond->false_type());
			REQUIRE(f != nullptr);
			REQUIRE(f->name()[0].value() == "D");
		}

		SECTION("chained conditional in false branch") {
			auto* outer =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias(
						 "type R = T extends U ? X : Y extends Z ? P : Q;")
						 .type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&outer->false_type());
			REQUIRE(inner != nullptr);

			auto* p =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&inner->true_type());
			REQUIRE(p != nullptr);
			REQUIRE(p->name()[0].value() == "P");
		}

		SECTION("parenthesized conditional in extends clause") {
			auto* outer =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends (B extends C ? D "
									  ": E) ? F : G;")
						 .type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&outer->extends_type());
			REQUIRE(inner != nullptr);
		}

		SECTION("union check type") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A | B extends C ? D : E;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* check =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&cond->check_type());
			REQUIRE(check != nullptr);
		}

		SECTION("keyof check type") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = keyof A extends B ? C : D;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* check =
				dynamic_cast<const tscc::parse::ast::type_operator_node*>(
					&cond->check_type());
			REQUIRE(check != nullptr);
		}

		SECTION("conditional inside tuple element") {
			auto* tuple =
				dynamic_cast<const tscc::parse::ast::tuple_type_node*>(
					&parse_type_alias("type T = [A extends B ? C : D];")
						 .type());
			REQUIRE(tuple != nullptr);
			REQUIRE(tuple->elements().size() == 1);

			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&tuple->elements()[0]->type());
			REQUIRE(cond != nullptr);
		}

		SECTION("infer in extends clause") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias(
						 "type T = A extends infer U ? U : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* inf =
				dynamic_cast<const tscc::parse::ast::infer_type_node*>(
					&cond->extends_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->infer_keyword()
						.is<tscc::lex::tokens::infer_token>());
			REQUIRE(inf->name().value() == "U");
			REQUIRE(inf->constraint() == nullptr);
		}

		SECTION("infer with constraint") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends infer U extends "
									  "string ? U : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* inf =
				dynamic_cast<const tscc::parse::ast::infer_type_node*>(
					&cond->extends_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->name().value() == "U");
			REQUIRE(inf->constraint() != nullptr);

			auto* constraint =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					inf->constraint());
			REQUIRE(constraint != nullptr);
			REQUIRE(constraint->keyword()
						.is<tscc::lex::tokens::string_token>());
		}

		SECTION("infer constraint re-binds before ? in parens") {
			// `infer U extends V ?` in a conditional-allowed context:
			// `extends V` re-binds as the extends clause of the enclosing
			// conditional and the infer stays bare (Microsoft rewinds the
			// constraint tryParse).
			auto* outer =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends (infer U extends "
									  "V ? 1 : 0) ? U : never;")
						 .type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&outer->extends_type());
			REQUIRE(inner != nullptr);

			auto* inf = dynamic_cast<const tscc::parse::ast::infer_type_node*>(
				&inner->check_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->name().value() == "U");
			REQUIRE(inf->constraint() == nullptr);

			auto* v =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&inner->extends_type());
			REQUIRE(v != nullptr);
			REQUIRE(v->name().size() == 1);
			REQUIRE(v->name()[0].value() == "V");
		}

		SECTION("infer constraint re-binds at the union level") {
			// The re-bound extends clause belongs to the conditional whose
			// check type encloses the infer — here `A | infer U`, not the
			// bare infer.
			auto* outer =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = X extends (A | infer U "
									  "extends V ? 1 : 0) ? U : never;")
						 .type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&outer->extends_type());
			REQUIRE(inner != nullptr);

			auto* check =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&inner->check_type());
			REQUIRE(check != nullptr);
			REQUIRE(check->members().size() == 2);

			auto* inf = dynamic_cast<const tscc::parse::ast::infer_type_node*>(
				check->members()[1].get());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->constraint() == nullptr);
		}

		SECTION("parenthesized infer constraint is kept without ?") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends (infer U extends "
									  "string) ? U : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* inf = dynamic_cast<const tscc::parse::ast::infer_type_node*>(
				&cond->extends_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->constraint() != nullptr);
		}

		SECTION("infer constraint may itself contain infer") {
			// The constraint stays within the extends clause of the
			// enclosing conditional, so nested infer declarations are
			// legal: `T extends infer U extends infer V ? ...`.
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends infer U extends "
									  "infer V ? U : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* inf = dynamic_cast<const tscc::parse::ast::infer_type_node*>(
				&cond->extends_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->name().value() == "U");

			auto* nested =
				dynamic_cast<const tscc::parse::ast::infer_type_node*>(
					inf->constraint());
			REQUIRE(nested != nullptr);
			REQUIRE(nested->name().value() == "V");
			REQUIRE(nested->constraint() == nullptr);
		}

		SECTION("infer in tuple rest pattern") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type E = T extends [infer F, ...infer "
									  "R] ? F : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* tuple =
				dynamic_cast<const tscc::parse::ast::tuple_type_node*>(
					&cond->extends_type());
			REQUIRE(tuple != nullptr);
			REQUIRE(tuple->elements().size() == 2);
			REQUIRE(tuple->elements()[1]->is_rest());

			auto* first =
				dynamic_cast<const tscc::parse::ast::infer_type_node*>(
					&tuple->elements()[0]->type());
			REQUIRE(first != nullptr);
			REQUIRE(first->name().value() == "F");
		}

		SECTION("ASI — conditional at EOF") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias("type T = A extends B ? C : D")
						 .type());
			REQUIRE(cond != nullptr);
		}

		SECTION("line break before extends ends the alias") {
			// Per Microsoft's grammar no line break is permitted before
			// `extends`; the alias completes via ASI and the dangling
			// `extends` is a declaration-level error.
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A\nextends B ? C : D;"),
				tscc::parse::declaration_or_statement_expected);
		}
	}

	SECTION("function type RHS") {
		SECTION("type T = () => void;") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = () => void;").type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->type_parameters().empty());
			REQUIRE(fn->parameters().empty());

			auto* ret =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&fn->return_type());
			REQUIRE(ret != nullptr);
			REQUIRE(ret->keyword().is<tscc::lex::tokens::void_token>());
		}

		SECTION("type T = (a: string, b?: number) => void;") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias(
						 "type T = (a: string, b?: number) => void;")
						 .type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 2);

			auto& a = *fn->parameters()[0];
			REQUIRE(a.name().value() == "a");
			REQUIRE(!a.is_optional());
			REQUIRE(!a.is_rest());
			REQUIRE(!a.is_this());
			REQUIRE(a.type() != nullptr);

			auto& b = *fn->parameters()[1];
			REQUIRE(b.name().value() == "b");
			REQUIRE(b.is_optional());

			auto* b_t =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					b.type());
			REQUIRE(b_t != nullptr);
			REQUIRE(b_t->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("rest parameter") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias(
						 "type T = (...rest: string[]) => void;")
						 .type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 1);
			REQUIRE(fn->parameters()[0]->is_rest());
		}

		SECTION("unannotated parameters") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = (a, b) => void;").type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 2);
			REQUIRE(fn->parameters()[0]->type() == nullptr);
			REQUIRE(fn->parameters()[1]->type() == nullptr);
		}

		SECTION("single-parameter ambiguity resolves to function") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = (a) => void;").type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 1);
			REQUIRE(fn->parameters()[0]->name().value() == "a");
			REQUIRE(fn->parameters()[0]->type() == nullptr);
		}

		SECTION("this parameter") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias(
						 "type T = (this: Foo, a: string) => void;")
						 .type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 2);
			REQUIRE(fn->parameters()[0]->is_this());
		}

		SECTION("generic function type") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = <U>(a: U) => U;").type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->type_parameters().size() == 1);
			REQUIRE(fn->type_parameters()[0]->name().value() == "U");
		}

		SECTION("return type binds looser than union") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = () => A | B;").type());
			REQUIRE(fn != nullptr);

			auto* ret = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&fn->return_type());
			REQUIRE(ret != nullptr);
			REQUIRE(ret->members().size() == 2);
		}

		SECTION("parenthesized function type in union") {
			auto* u = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&parse_type_alias("type T = (() => A) | B;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					u->members()[0].get());
			REQUIRE(fn != nullptr);
		}

		SECTION("array of function type") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = ((a: string) => void)[];")
						 .type());
			REQUIRE(arr != nullptr);

			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&arr->element_type());
			REQUIRE(fn != nullptr);
		}

		SECTION("curried function type") {
			auto* outer =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = () => () => void;").type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&outer->return_type());
			REQUIRE(inner != nullptr);
		}

		SECTION("function type parameter annotation") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias(
						 "type T = (cb: (a: string) => void) => void;")
						 .type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 1);

			auto* cb =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					fn->parameters()[0]->type());
			REQUIRE(cb != nullptr);
		}

		SECTION("trailing comma in parameters") {
			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&parse_type_alias("type T = (a: string,) => void;")
						 .type());
			REQUIRE(fn != nullptr);
			REQUIRE(fn->parameters().size() == 1);
		}

		SECTION("infer in function type within extends clause") {
			auto* cond =
				dynamic_cast<const tscc::parse::ast::conditional_type_node*>(
					&parse_type_alias(
						 "type T = A extends () => infer R ? R : never;")
						 .type());
			REQUIRE(cond != nullptr);

			auto* fn =
				dynamic_cast<const tscc::parse::ast::function_type_node*>(
					&cond->extends_type());
			REQUIRE(fn != nullptr);

			auto* inf =
				dynamic_cast<const tscc::parse::ast::infer_type_node*>(
					&fn->return_type());
			REQUIRE(inf != nullptr);
			REQUIRE(inf->name().value() == "R");
		}
	}

	SECTION("constructor type RHS") {
		SECTION("type T = new () => Foo;") {
			auto* ctor =
				dynamic_cast<const tscc::parse::ast::constructor_type_node*>(
					&parse_type_alias("type T = new () => Foo;").type());
			REQUIRE(ctor != nullptr);
			REQUIRE(!ctor->is_abstract());
			REQUIRE(ctor->abstract_keyword() == nullptr);
			REQUIRE(ctor->parameters().empty());

			auto* ret =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&ctor->return_type());
			REQUIRE(ret != nullptr);
			REQUIRE(ret->name()[0].value() == "Foo");
		}

		SECTION("abstract constructor type") {
			auto* ctor =
				dynamic_cast<const tscc::parse::ast::constructor_type_node*>(
					&parse_type_alias(
						 "type T = abstract new (a: string) => Foo;")
						 .type());
			REQUIRE(ctor != nullptr);
			REQUIRE(ctor->is_abstract());
			REQUIRE(ctor->parameters().size() == 1);
		}

		SECTION("generic constructor type") {
			auto* ctor =
				dynamic_cast<const tscc::parse::ast::constructor_type_node*>(
					&parse_type_alias("type T = new <U>(a: U) => Foo<U>;")
						 .type());
			REQUIRE(ctor != nullptr);
			REQUIRE(ctor->type_parameters().size() == 1);
		}
	}

	SECTION("array type RHS") {
		SECTION("type T = string[];") {
			auto& node = parse_type_alias("type T = string[];");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&node.type());
			REQUIRE(arr != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&arr->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = string[][];") {
			auto* outer =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = string[][];").type());
			REQUIRE(outer != nullptr);

			auto* inner =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&outer->element_type());
			REQUIRE(inner != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&inner->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = Foo[];") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = Foo[];").type());
			REQUIRE(arr != nullptr);

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&arr->element_type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0]
						->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(ref->name()[0].value() == "Foo");
			REQUIRE(ref->type_arguments().empty());
		}
	}

	SECTION("union type RHS") {
		SECTION("type Opt = string | number;") {
			auto& node = parse_type_alias("type Opt = string | number;");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "Opt");
			REQUIRE(node.type_parameters().empty());

			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&node.type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->keyword().is<tscc::lex::tokens::string_token>());

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = string | number | boolean;") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias(
						"type T = string | number | boolean;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 3);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->keyword().is<tscc::lex::tokens::string_token>());

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->keyword().is<tscc::lex::tokens::number_token>());

			auto* m2 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[2].get());
			REQUIRE(m2 != nullptr);
			REQUIRE(m2->keyword().is<tscc::lex::tokens::boolean_token>());
		}

		SECTION("type T = | string | number; — leading pipe") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias("type T = | string | number;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->keyword().is<tscc::lex::tokens::string_token>());

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = string | 42 | true | null;") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias(
						"type T = string | 42 | true | null;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 4);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->keyword().is<tscc::lex::tokens::string_token>());

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					u->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->minus_token() == nullptr);
			REQUIRE(m1->value_token()
						.is<tscc::lex::tokens::constant_value_token>());

			auto* m2 =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					u->members()[2].get());
			REQUIRE(m2 != nullptr);
			REQUIRE(m2->value_token().is<tscc::lex::tokens::true_token>());

			auto* m3 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[3].get());
			REQUIRE(m3 != nullptr);
			REQUIRE(m3->keyword().is<tscc::lex::tokens::null_token>());
		}

		SECTION("single type is not a union") {
			auto& t = parse_type_alias("type T = string;").type();
			REQUIRE(
				dynamic_cast<const tscc::parse::ast::union_type_node*>(&t)
				== nullptr);
			REQUIRE(
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(&t)
				!= nullptr);
		}
	}

	SECTION("intersection type RHS") {
		SECTION("type Both = A & B;") {
			auto& node = parse_type_alias("type Both = A & B;");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "Both");
			REQUIRE(node.type_parameters().empty());

			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&node.type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->name().size() == 1);
			REQUIRE(m0->name()[0].value() == "A");
			REQUIRE(m0->type_arguments().empty());

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->name().size() == 1);
			REQUIRE(m1->name()[0].value() == "B");
			REQUIRE(m1->type_arguments().empty());
		}

		SECTION("type T = A & B & C;") {
			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&parse_type_alias("type T = A & B & C;").type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 3);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->name()[0].value() == "A");

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->name()[0].value() == "B");

			auto* m2 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[2].get());
			REQUIRE(m2 != nullptr);
			REQUIRE(m2->name()[0].value() == "C");
		}

		SECTION("type T = & A & B; — leading ampersand") {
			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&parse_type_alias("type T = & A & B;").type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);

			auto* m0 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[0].get());
			REQUIRE(m0 != nullptr);
			REQUIRE(m0->name()[0].value() == "A");

			auto* m1 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[1].get());
			REQUIRE(m1 != nullptr);
			REQUIRE(m1->name()[0].value() == "B");
		}

		SECTION("single type is not an intersection") {
			auto& t = parse_type_alias("type T = Foo;").type();
			REQUIRE(
				dynamic_cast<
					const tscc::parse::ast::intersection_type_node*>(&t)
				== nullptr);
		}
	}

	SECTION("precedence") {
		SECTION("type T = A | B & C; — union vs intersection") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias("type T = A | B & C;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* first =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					u->members()[0].get());
			REQUIRE(first != nullptr);
			REQUIRE(first->name()[0].value() == "A");

			auto* second =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					u->members()[1].get());
			REQUIRE(second != nullptr);
			REQUIRE(second->members().size() == 2);

			auto* b =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					second->members()[0].get());
			REQUIRE(b != nullptr);
			REQUIRE(b->name()[0].value() == "B");

			auto* c =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					second->members()[1].get());
			REQUIRE(c != nullptr);
			REQUIRE(c->name()[0].value() == "C");
		}

		SECTION("type T = string[] | number; — array higher than union") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias("type T = string[] | number;").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					u->members()[0].get());
			REQUIRE(arr != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&arr->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->keyword().is<tscc::lex::tokens::string_token>());

			auto* num =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					u->members()[1].get());
			REQUIRE(num != nullptr);
			REQUIRE(num->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = A[] & B; — array higher than intersection") {
			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&parse_type_alias("type T = A[] & B;").type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					i->members()[0].get());
			REQUIRE(arr != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&arr->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->name()[0].value() == "A");

			auto* b =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[1].get());
			REQUIRE(b != nullptr);
			REQUIRE(b->name()[0].value() == "B");
		}
	}

	SECTION("parenthesized type RHS") {
		SECTION("type T = (string); — parens pass through inner type") {
			auto& node = parse_type_alias("type T = (string);");

			REQUIRE(node.name().value() == "T");
			REQUIRE(node.type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&node.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = (A | B)[]; — parenthesized union then array") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = (A | B)[];").type());
			REQUIRE(arr != nullptr);

			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&arr->element_type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* a =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					u->members()[0].get());
			REQUIRE(a != nullptr);
			REQUIRE(a->name()[0].value() == "A");

			auto* b =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					u->members()[1].get());
			REQUIRE(b != nullptr);
			REQUIRE(b->name()[0].value() == "B");
		}

		SECTION("type T = ((string)); — nested parens pass through") {
			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&parse_type_alias("type T = ((string));").type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type T = (A & B)[]; — parenthesized intersection then array") {
			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&parse_type_alias("type T = (A & B)[];").type());
			REQUIRE(arr != nullptr);

			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&arr->element_type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);
		}
	}

	SECTION("complex combinations") {
		SECTION("type T = string[] | number[];") {
			auto* u =
				dynamic_cast<const tscc::parse::ast::union_type_node*>(
					&parse_type_alias("type T = string[] | number[];").type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);

			auto* arr0 =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					u->members()[0].get());
			REQUIRE(arr0 != nullptr);
			auto* elem0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&arr0->element_type());
			REQUIRE(elem0 != nullptr);
			REQUIRE(elem0->keyword().is<tscc::lex::tokens::string_token>());

			auto* arr1 =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					u->members()[1].get());
			REQUIRE(arr1 != nullptr);
			auto* elem1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&arr1->element_type());
			REQUIRE(elem1 != nullptr);
			REQUIRE(elem1->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("type T = Foo<string> & Bar<number>;") {
			auto* i =
				dynamic_cast<const tscc::parse::ast::intersection_type_node*>(
					&parse_type_alias(
						"type T = Foo<string> & Bar<number>;").type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);

			auto* ref0 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[0].get());
			REQUIRE(ref0 != nullptr);
			REQUIRE(ref0->name().size() == 1);
			REQUIRE(ref0->name()[0].value() == "Foo");
			REQUIRE(ref0->type_arguments().size() == 1);
			auto* arg0 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					ref0->type_arguments()[0].get());
			REQUIRE(arg0 != nullptr);
			REQUIRE(arg0->keyword().is<tscc::lex::tokens::string_token>());

			auto* ref1 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					i->members()[1].get());
			REQUIRE(ref1 != nullptr);
			REQUIRE(ref1->name().size() == 1);
			REQUIRE(ref1->name()[0].value() == "Bar");
			REQUIRE(ref1->type_arguments().size() == 1);
			auto* arg1 =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					ref1->type_arguments()[0].get());
			REQUIRE(arg1 != nullptr);
			REQUIRE(arg1->keyword().is<tscc::lex::tokens::number_token>());
		}
	}

	SECTION("type parameters") {
		SECTION("type Generic<T> = T[];") {
			auto& node = parse_type_alias("type Generic<T> = T[];");

			REQUIRE(node.declare_keyword() == nullptr);
			REQUIRE(!node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.name().value() == "Generic");
			REQUIRE(node.type_parameters().size() == 1);

			auto& param = *node.type_parameters()[0];
			REQUIRE(param.name());
			REQUIRE(param.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(param.name().value() == "T");
			REQUIRE(!param.has_in());
			REQUIRE(!param.has_out());
			REQUIRE(param.constraint() == nullptr);
			REQUIRE(param.default_type() == nullptr);

			auto* arr =
				dynamic_cast<const tscc::parse::ast::array_type_node*>(
					&node.type());
			REQUIRE(arr != nullptr);

			auto* elem =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&arr->element_type());
			REQUIRE(elem != nullptr);
			REQUIRE(elem->name().size() == 1);
			REQUIRE(elem->name()[0].value() == "T");
			REQUIRE(elem->type_arguments().empty());
		}

		SECTION("type Map<K, V> = Record<K, V>;") {
			auto& node = parse_type_alias("type Map<K, V> = Record<K, V>;");

			REQUIRE(node.name().value() == "Map");
			REQUIRE(node.type_parameters().size() == 2);

			auto& k = *node.type_parameters()[0];
			REQUIRE(k.name());
			REQUIRE(k.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(k.name().value() == "K");
			REQUIRE(!k.has_in());
			REQUIRE(!k.has_out());
			REQUIRE(k.constraint() == nullptr);
			REQUIRE(k.default_type() == nullptr);

			auto& v = *node.type_parameters()[1];
			REQUIRE(v.name());
			REQUIRE(v.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(v.name().value() == "V");
			REQUIRE(!v.has_in());
			REQUIRE(!v.has_out());
			REQUIRE(v.constraint() == nullptr);
			REQUIRE(v.default_type() == nullptr);

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0].value() == "Record");
			REQUIRE(ref->type_arguments().size() == 2);

			auto* targ0 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					ref->type_arguments()[0].get());
			REQUIRE(targ0 != nullptr);
			REQUIRE(targ0->name()[0].value() == "K");
			REQUIRE(targ0->type_arguments().empty());

			auto* targ1 =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					ref->type_arguments()[1].get());
			REQUIRE(targ1 != nullptr);
			REQUIRE(targ1->name()[0].value() == "V");
			REQUIRE(targ1->type_arguments().empty());
		}

		SECTION("type Bounded<T extends string> = T;") {
			auto& node =
				parse_type_alias("type Bounded<T extends string> = T;");

			REQUIRE(node.name().value() == "Bounded");
			REQUIRE(node.type_parameters().size() == 1);

			auto& param = *node.type_parameters()[0];
			REQUIRE(param.name().value() == "T");
			REQUIRE(!param.has_in());
			REQUIRE(!param.has_out());
			REQUIRE(param.constraint() != nullptr);
			REQUIRE(param.default_type() == nullptr);

			auto* constraint =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					param.constraint());
			REQUIRE(constraint != nullptr);
			REQUIRE(
				constraint->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("type WithDefault<T = string> = T;") {
			auto& node =
				parse_type_alias("type WithDefault<T = string> = T;");

			REQUIRE(node.name().value() == "WithDefault");
			REQUIRE(node.type_parameters().size() == 1);

			auto& param = *node.type_parameters()[0];
			REQUIRE(param.name().value() == "T");
			REQUIRE(!param.has_in());
			REQUIRE(!param.has_out());
			REQUIRE(param.constraint() == nullptr);
			REQUIRE(param.default_type() != nullptr);

			auto* def =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					param.default_type());
			REQUIRE(def != nullptr);
			REQUIRE(def->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION(R"(type Full<T extends string = "hi"> = T;)") {
			auto& node = parse_type_alias(
				R"(type Full<T extends string = "hi"> = T;)");

			REQUIRE(node.name().value() == "Full");
			REQUIRE(node.type_parameters().size() == 1);

			auto& param = *node.type_parameters()[0];
			REQUIRE(param.name().value() == "T");
			REQUIRE(!param.has_in());
			REQUIRE(!param.has_out());
			REQUIRE(param.constraint() != nullptr);
			REQUIRE(param.default_type() != nullptr);

			auto* constraint =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					param.constraint());
			REQUIRE(constraint != nullptr);
			REQUIRE(
				constraint->keyword().is<tscc::lex::tokens::string_token>());

			auto* def =
				dynamic_cast<const tscc::parse::ast::literal_type_node*>(
					param.default_type());
			REQUIRE(def != nullptr);
			REQUIRE(def->minus_token() == nullptr);
			REQUIRE(def->value_token()
						.is<tscc::lex::tokens::constant_value_token>());
		}

		SECTION("variance modifiers") {
			SECTION("type Contra<in T> = T;") {
				auto& node = parse_type_alias("type Contra<in T> = T;");

				REQUIRE(node.type_parameters().size() == 1);

				auto& param = *node.type_parameters()[0];
				REQUIRE(param.name().value() == "T");
				REQUIRE(param.has_in());
				REQUIRE(!param.has_out());
				REQUIRE(param.constraint() == nullptr);
				REQUIRE(param.default_type() == nullptr);
			}

			SECTION("type Covar<out T> = T;") {
				auto& node = parse_type_alias("type Covar<out T> = T;");

				REQUIRE(node.type_parameters().size() == 1);

				auto& param = *node.type_parameters()[0];
				REQUIRE(param.name().value() == "T");
				REQUIRE(!param.has_in());
				REQUIRE(param.has_out());
				REQUIRE(param.constraint() == nullptr);
				REQUIRE(param.default_type() == nullptr);
			}

			SECTION("type Invariant<in out T> = T;") {
				auto& node =
					parse_type_alias("type Invariant<in out T> = T;");

				REQUIRE(node.type_parameters().size() == 1);

				auto& param = *node.type_parameters()[0];
				REQUIRE(param.name().value() == "T");
				REQUIRE(param.has_in());
				REQUIRE(param.has_out());
				REQUIRE(param.constraint() == nullptr);
				REQUIRE(param.default_type() == nullptr);
			}
		}
	}

	SECTION("declare type alias") {
		SECTION("declare type Foo = string;") {
			auto& node = parse_type_alias("declare type Foo = string;");

			REQUIRE(node.declare_keyword() != nullptr);
			REQUIRE(
				node.declare_keyword()->is<tscc::lex::tokens::declare_token>());
			REQUIRE(node.declare_keyword()->location().line() == 0);
			REQUIRE(node.declare_keyword()->location().column() == 0);
			REQUIRE(node.ambient());
			REQUIRE(node.keyword() != nullptr);
			REQUIRE(node.keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(node.keyword()->location().line() == 0);
			REQUIRE(node.keyword()->location().column() == 8);
			REQUIRE(node.name());
			REQUIRE(node.name()->is<tscc::lex::tokens::identifier_token>());
			REQUIRE(node.name().value() == "Foo");
			REQUIRE(node.type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&node.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}
	}

	SECTION("type alias in namespace") {
		SECTION("namespace N { type Foo = string; }") {
			auto result = test_utils::parse_source(
				"namespace N { type Foo = string; }");
			auto& ns =
				dynamic_cast<const tscc::parse::ast::namespace_node&>(
					*result.root->children().front());
			REQUIRE(ns.children().size() == 1);

			auto* alias =
				dynamic_cast<const tscc::parse::ast::type_node*>(
					ns.children()[0].get());
			REQUIRE(alias != nullptr);
			REQUIRE(alias->parent() == &ns);
			REQUIRE(alias->declare_keyword() == nullptr);
			REQUIRE(!alias->ambient());
			REQUIRE(alias->keyword() != nullptr);
			REQUIRE(alias->keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(alias->name().value() == "Foo");
			REQUIRE(alias->type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&alias->type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}
	}

	SECTION("type alias in declare module") {
		SECTION(R"(declare module "m" { type Foo = string; })") {
			auto result = test_utils::parse_source(
				R"(declare module "m" { type Foo = string; })");
			auto& dm =
				dynamic_cast<const tscc::parse::ast::declare_module_node&>(
					*result.root->children().front());
			REQUIRE(dm.children().size() == 1);

			auto* alias =
				dynamic_cast<const tscc::parse::ast::type_node*>(
					dm.children()[0].get());
			REQUIRE(alias != nullptr);
			REQUIRE(alias->parent() == &dm);
			REQUIRE(alias->declare_keyword() == nullptr);
			REQUIRE(!alias->ambient());
			REQUIRE(alias->keyword() != nullptr);
			REQUIRE(alias->keyword()->is<tscc::lex::tokens::type_token>());
			REQUIRE(alias->name().value() == "Foo");
			REQUIRE(alias->type_parameters().empty());

			auto* kw =
				dynamic_cast<const tscc::parse::ast::keyword_type_node*>(
					&alias->type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}
	}

	SECTION("source locations") {
		SECTION("type keyword location") {
			auto& node = parse_type_alias("type Foo = string;");

			REQUIRE(node.keyword()->location().line() == 0);
			REQUIRE(node.keyword()->location().column() == 0);
		}

		SECTION("type alias on second line") {
			auto& node = parse_type_alias("\ntype Foo = string;");

			REQUIRE(node.keyword()->location().line() == 1);
			REQUIRE(node.keyword()->location().column() == 0);
		}

		SECTION("name location") {
			auto& node = parse_type_alias("type Foo = string;");

			REQUIRE(node.name()->location().line() == 0);
			REQUIRE(node.name()->location().column() == 5);
		}
	}

	SECTION("parse errors") {
		SECTION("missing name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type = string;"),
				tscc::parse::expected_token);
		}

		SECTION("missing equals") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo string;"),
				tscc::parse::expected_token);
		}

		SECTION("missing RHS type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo = ;"),
				tscc::parse::expected_token);
		}

		SECTION("empty type parameter list") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo<> = string;"),
				tscc::parse::expected_token);
		}

		SECTION("duplicate in modifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo<in in T> = T;"),
				tscc::parse::expected_token);
		}

		SECTION("duplicate out modifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo<out out T> = T;"),
				tscc::parse::expected_token);
		}

		SECTION("wrong order out in") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type Foo<out in T> = T;"),
				tscc::parse::expected_token);
		}

		SECTION("missing type after |") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A |;"),
				tscc::parse::expected_token);
		}

		SECTION("missing type after &") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A &;"),
				tscc::parse::expected_token);
		}

		SECTION("unclosed parenthesized type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = (string;"),
				tscc::parse::expected_token);
		}

		SECTION("trailing dot in qualified name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A.;"),
				tscc::parse::expected_token);
		}

		SECTION("unclosed type argument list") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = Map<string;"),
				tscc::parse::expected_token);
		}

		SECTION("minus without numeric literal") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = -string;"),
				tscc::parse::expected_token);
		}

		SECTION("empty parentheses") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = ();"),
				tscc::parse::expected_token);
		}

		SECTION("same-line type aliases without semicolon (no ASI)") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type X = string type Y = number"),
				tscc::parse::expected_token);
		}

		SECTION("typeof without entity name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof;"),
				tscc::parse::expected_token);
		}

		SECTION("typeof with non-identifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof 1;"),
				tscc::parse::expected_token);
		}

		SECTION("typeof with trailing dot") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof A.;"),
				tscc::parse::expected_token);
		}

		SECTION("typeof at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("typeof with trailing dot at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof A."),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("unclosed typeof type argument list") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = typeof X<string;"),
				tscc::parse::expected_token);
		}

		SECTION("import type missing open paren") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import \"mod\";"),
				tscc::parse::expected_token);
		}

		SECTION("import type missing specifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import();"),
				tscc::parse::expected_token);
		}

		SECTION("import type non-string specifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(42);"),
				tscc::parse::expected_token);
		}

		SECTION("import type identifier specifier") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(mod);"),
				tscc::parse::expected_token);
		}

		SECTION("import type missing close paren") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(\"mod\";"),
				tscc::parse::expected_token);
		}

		SECTION("import type trailing dot") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(\"mod\").;"),
				tscc::parse::expected_token);
		}

		SECTION("import type unclosed at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(\"mod\""),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("import type trailing dot at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(\"mod\")."),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("import type attributes missing open brace") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = import(\"mod\", );"),
				tscc::parse::expected_token);
		}

		SECTION("import type attributes wrong key") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = import(\"mod\", { foo: {} });"),
				tscc::parse::expected_token);
		}

		SECTION("import type attributes missing colon") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = import(\"mod\", { with {} });"),
				tscc::parse::expected_token);
		}

		SECTION("import type attributes non-string value") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = import(\"mod\", { with: { mode: bad } });"),
				tscc::parse::expected_token);
		}

		SECTION("import type attributes unclosed wrapper") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = import(\"mod\", { with: {} );"),
				tscc::parse::expected_token);
		}

		SECTION("readonly on non-array type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = readonly string;"),
				tscc::parse::readonly_only_on_array_and_tuple_types);
		}

		SECTION("readonly on type reference") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = readonly X;"),
				tscc::parse::readonly_only_on_array_and_tuple_types);
		}

		SECTION("readonly readonly requires parentheses") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = readonly readonly string[][];"),
				tscc::parse::readonly_only_on_array_and_tuple_types);
		}

		SECTION("readonly on parenthesized array") {
			// `readonly` requires an array/tuple *literal*; the
			// parentheses disqualify it (TS1354).
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = readonly (string[]);"),
				tscc::parse::readonly_only_on_array_and_tuple_types);
		}

		SECTION("readonly on parenthesized tuple") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = readonly ([string, number]);"),
				tscc::parse::readonly_only_on_array_and_tuple_types);
		}

		SECTION("unique on parenthesized symbol") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = unique (symbol);"),
				tscc::parse::expected_token);
		}

		SECTION("unique on non-symbol keyword") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = unique string;"),
				tscc::parse::expected_token);
		}

		SECTION("unique on symbol array") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = unique symbol[];"),
				tscc::parse::expected_token);
		}

		SECTION("keyof without operand") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = keyof;"),
				tscc::parse::expected_token);
		}

		SECTION("keyof at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = keyof"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("private identifier as member name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { #x: string };"),
				tscc::parse::
					private_identifiers_not_allowed_outside_class_bodies);
		}

		SECTION("private identifier as method name") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { #x(): void };"),
				tscc::parse::
					private_identifiers_not_allowed_outside_class_bodies);
		}

		SECTION("private identifier as first parameter") {
			// Microsoft never treats `#a` as a parameter start, so `(#a:`
			// keeps the parenthesized-type reading and fails at the colon
			// with TS1005 "')' expected.".
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type F = (#a: string) => void;"),
				tscc::parse::expected_token);
		}

		SECTION("private identifier as later parameter") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type F = (a: string, #b: string) => void;"),
				tscc::parse::private_identifiers_cannot_be_used_as_parameters);
		}

		SECTION("private identifier as rest parameter") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type F = (...#r: string[]) => void;"),
				tscc::parse::private_identifiers_cannot_be_used_as_parameters);
		}

		SECTION("private identifier arrow stays a paren type") {
			// `(#x)` is a parenthesized type, so the following `=>` is a
			// stray token (Microsoft: TS1005 "';' expected.").
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type F = (#x) => void;"),
				tscc::parse::expected_token);
		}

		SECTION("parenthesized private identifier reference parses") {
			// Matches Microsoft's parser; resolution fails later (TS2304).
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = (#x);").type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0].value() == "#x");
		}

		SECTION("private identifier as type reference parses") {
			// Matches Microsoft's parser: `#x` in a type position becomes
			// a reference and fails name resolution at check time (TS2304).
			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&parse_type_alias("type T = #x;").type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
			REQUIRE(ref->name()[0].value() == "#x");
		}

		SECTION("infer outside conditional") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = infer U;"),
				tscc::parse::infer_only_in_conditional_extends);
		}

		SECTION("infer in true branch") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = A extends B ? infer C : D;"),
				tscc::parse::infer_only_in_conditional_extends);
		}

		SECTION("nested conditional in extends clause without parens") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = A extends B extends C ? D : E ? F : G;"),
				tscc::parse::expected_token);
		}

		SECTION("conditional missing colon") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A extends B ? C;"),
				tscc::parse::expected_token);
		}

		SECTION("conditional missing extends type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A extends ? C : D;"),
				tscc::parse::expected_token);
		}

		SECTION("conditional unfinished at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A extends B ? C :"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("function type in union constituent") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A | () => B;"),
				tscc::parse::function_type_must_be_parenthesized_in_union);
		}

		SECTION("function type in intersection constituent") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A & () => B;"),
				tscc::parse::
					function_type_must_be_parenthesized_in_intersection);
		}

		SECTION("constructor type in union constituent") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A | new () => B;"),
				tscc::parse::
					constructor_type_must_be_parenthesized_in_union);
		}

		SECTION("constructor type in intersection constituent") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = A & new () => B;"),
				tscc::parse::
					constructor_type_must_be_parenthesized_in_intersection);
		}

		SECTION("function type as keyof operand") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = keyof () => A;"),
				tscc::parse::expected_token);
		}

		SECTION("function type missing arrow") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = (a: string) void;"),
				tscc::parse::expected_token);
		}

		SECTION("abstract without new") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = abstract (a) => void;"),
				tscc::parse::expected_token);
		}

		SECTION("parameter initializer") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = (a = 1) => void;"),
				tscc::parse::expected_token);
		}

		SECTION("missing parameter after comma separator") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = (, a) => void;"),
				tscc::parse::expected_token);
		}

		SECTION("function type unfinished at EOF") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = (a: string) =>"),
				tscc::parse::unexpected_end_of_text);
		}
	}
}

TEST_CASE("object type literals", "[parser][type][object]") {
	using namespace tscc::parse::ast;

	auto get_object = [](const type_node& alias) -> const object_type_node& {
		auto* obj = dynamic_cast<const object_type_node*>(&alias.type());
		REQUIRE(obj != nullptr);
		return *obj;
	};

	auto get_property = [](const object_type_node& obj,
						   size_t i) -> const property_signature_node& {
		REQUIRE(i < obj.members().size());
		auto* prop = dynamic_cast<const property_signature_node*>(
			obj.members()[i].get());
		REQUIRE(prop != nullptr);
		return *prop;
	};

	auto get_index = [](const object_type_node& obj,
						size_t i) -> const index_signature_node& {
		REQUIRE(i < obj.members().size());
		auto* idx = dynamic_cast<const index_signature_node*>(
			obj.members()[i].get());
		REQUIRE(idx != nullptr);
		return *idx;
	};

	SECTION("property signatures") {
		SECTION("single property with semicolon") {
			auto& alias = parse_type_alias("type T = { a: string };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 1);

			auto& prop = get_property(obj, 0);
			REQUIRE(!prop.name().is_computed());
			REQUIRE(prop.name().token().is<tscc::lex::tokens::identifier_token>());
			REQUIRE(prop.readonly_keyword() == nullptr);
			REQUIRE(prop.question_mark() == nullptr);

			auto* kw =
				dynamic_cast<const keyword_type_node*>(prop.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("multiple properties, semicolon-separated") {
			auto& alias = parse_type_alias(
				"type T = { a: string; b: number };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 2);

			auto& a = get_property(obj, 0);
			auto& b = get_property(obj, 1);

			auto* a_t = dynamic_cast<const keyword_type_node*>(a.type());
			auto* b_t = dynamic_cast<const keyword_type_node*>(b.type());
			REQUIRE(a_t != nullptr);
			REQUIRE(b_t != nullptr);
			REQUIRE(a_t->keyword().is<tscc::lex::tokens::string_token>());
			REQUIRE(b_t->keyword().is<tscc::lex::tokens::number_token>());
		}

		SECTION("multiple properties, comma-separated") {
			auto& alias = parse_type_alias(
				"type T = { a: string, b: number };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 2);
		}

		SECTION("multiple properties, newline-separated") {
			auto& alias = parse_type_alias(
				"type T = {\n  a: string\n  b: number\n};");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 2);
		}

		SECTION("trailing separator allowed") {
			auto& alias = parse_type_alias("type T = { a: string; };");
			REQUIRE(get_object(alias).members().size() == 1);
		}

		SECTION("empty object type literal") {
			auto& alias = parse_type_alias("type T = {};");
			REQUIRE(get_object(alias).members().empty());
		}

		SECTION("optional property") {
			auto& alias = parse_type_alias("type T = { name?: string };");
			auto& prop = get_property(get_object(alias), 0);
			REQUIRE(prop.question_mark() != nullptr);
		}

		SECTION("readonly property") {
			auto& alias = parse_type_alias("type T = { readonly x: number };");
			auto& prop = get_property(get_object(alias), 0);
			REQUIRE(prop.readonly_keyword() != nullptr);
			REQUIRE(prop.question_mark() == nullptr);
		}

		SECTION("readonly and optional") {
			auto& alias =
				parse_type_alias("type T = { readonly name?: string };");
			auto& prop = get_property(get_object(alias), 0);
			REQUIRE(prop.readonly_keyword() != nullptr);
			REQUIRE(prop.question_mark() != nullptr);
		}

		SECTION("nested object type") {
			auto& alias = parse_type_alias(
				"type T = { inner: { deep: boolean } };");
			auto& outer = get_object(alias);
			REQUIRE(outer.members().size() == 1);

			auto& outer_prop = get_property(outer, 0);
			auto* inner_obj =
				dynamic_cast<const object_type_node*>(outer_prop.type());
			REQUIRE(inner_obj != nullptr);
			REQUIRE(inner_obj->members().size() == 1);

			auto& inner_prop = get_property(*inner_obj, 0);
			auto* inner_t =
				dynamic_cast<const keyword_type_node*>(inner_prop.type());
			REQUIRE(inner_t != nullptr);
			REQUIRE(inner_t->keyword().is<tscc::lex::tokens::boolean_token>());
		}
	}

	SECTION("index signatures") {
		SECTION("[key: string]: MyClass") {
			auto& alias =
				parse_type_alias("type Dict = { [key: string]: MyClass };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 1);

			auto& idx = get_index(obj, 0);
			REQUIRE(idx.readonly_keyword() == nullptr);
			REQUIRE(idx.key_name().is<tscc::lex::tokens::identifier_token>());

			auto* key_t =
				dynamic_cast<const keyword_type_node*>(&idx.key_type());
			REQUIRE(key_t != nullptr);
			REQUIRE(key_t->keyword().is<tscc::lex::tokens::string_token>());

			auto* val_t =
				dynamic_cast<const type_reference_node*>(&idx.value_type());
			REQUIRE(val_t != nullptr);
		}

		SECTION("[k: number]: boolean") {
			auto& alias =
				parse_type_alias("type T = { [k: number]: boolean };");
			auto& idx = get_index(get_object(alias), 0);

			auto* key_t =
				dynamic_cast<const keyword_type_node*>(&idx.key_type());
			REQUIRE(key_t != nullptr);
			REQUIRE(key_t->keyword().is<tscc::lex::tokens::number_token>());

			auto* val_t =
				dynamic_cast<const keyword_type_node*>(&idx.value_type());
			REQUIRE(val_t != nullptr);
			REQUIRE(val_t->keyword().is<tscc::lex::tokens::boolean_token>());
		}

		SECTION("readonly [k: string]: T") {
			auto& alias =
				parse_type_alias("type T = { readonly [k: string]: U };");
			auto& idx = get_index(get_object(alias), 0);
			REQUIRE(idx.readonly_keyword() != nullptr);
		}
	}

	SECTION("mixed members") {
		auto& alias = parse_type_alias(
			"type T = { name: string; [key: string]: any };");
		auto& obj = get_object(alias);
		REQUIRE(obj.members().size() == 2);

		get_property(obj, 0);
		get_index(obj, 1);
	}

	SECTION("signature members") {
		SECTION("property without type annotation") {
			auto& alias = parse_type_alias("type T = { a };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 1);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.type() == nullptr);
		}

		SECTION("call signature") {
			auto& alias = parse_type_alias("type T = { (x: number): string };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 1);

			auto* call = dynamic_cast<const call_signature_node*>(
				obj.members()[0].get());
			REQUIRE(call != nullptr);
			REQUIRE(call->parameters().size() == 1);
			REQUIRE(call->return_type() != nullptr);
		}

		SECTION("generic call signature") {
			auto& alias = parse_type_alias("type T = { <U>(x: U): U };");
			auto& obj = get_object(alias);

			auto* call = dynamic_cast<const call_signature_node*>(
				obj.members()[0].get());
			REQUIRE(call != nullptr);
			REQUIRE(call->type_parameters().size() == 1);
		}

		SECTION("construct signature") {
			auto& alias = parse_type_alias("type T = { new (): Foo };");
			auto& obj = get_object(alias);

			auto* ctor = dynamic_cast<const construct_signature_node*>(
				obj.members()[0].get());
			REQUIRE(ctor != nullptr);
			REQUIRE(ctor->parameters().empty());
			REQUIRE(ctor->return_type() != nullptr);
		}

		SECTION("property named new") {
			auto& alias = parse_type_alias("type T = { new: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.type() != nullptr);
		}

		SECTION("method signature") {
			auto& alias = parse_type_alias(
				"type T = { f(x: number): string };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(!method->is_optional());
			REQUIRE(method->parameters().size() == 1);
			REQUIRE(method->return_type() != nullptr);
		}

		SECTION("optional method signature") {
			auto& alias = parse_type_alias("type T = { f?(): void };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->is_optional());
		}

		SECTION("generic method signature") {
			auto& alias = parse_type_alias("type T = { f<U>(x: U): U };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->type_parameters().size() == 1);
		}

		SECTION("method without return annotation") {
			auto& alias = parse_type_alias("type T = { f() };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->return_type() == nullptr);
		}

		SECTION("get accessor") {
			auto& alias = parse_type_alias(
				"type T = { get x(): number };");
			auto& obj = get_object(alias);

			auto* acc = dynamic_cast<const accessor_signature_node*>(
				obj.members()[0].get());
			REQUIRE(acc != nullptr);
			REQUIRE(acc->is_getter());
			REQUIRE(acc->parameters().empty());
			REQUIRE(acc->return_type() != nullptr);
		}

		SECTION("set accessor") {
			auto& alias = parse_type_alias(
				"type T = { set x(value: number) };");
			auto& obj = get_object(alias);

			auto* acc = dynamic_cast<const accessor_signature_node*>(
				obj.members()[0].get());
			REQUIRE(acc != nullptr);
			REQUIRE(!acc->is_getter());
			REQUIRE(acc->parameters().size() == 1);
			REQUIRE(acc->return_type() == nullptr);
		}

		SECTION("get and set pair") {
			auto& alias = parse_type_alias(
				"type T = { get x(): number; set x(v: number) };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 2);
		}

		SECTION("property named get") {
			auto& alias = parse_type_alias("type T = { get: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.type() != nullptr);
		}

		SECTION("property named readonly") {
			auto& alias = parse_type_alias("type T = { readonly: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.readonly_keyword() == nullptr);
			REQUIRE(prop.type() != nullptr);
		}

		SECTION("mixed members") {
			auto& alias = parse_type_alias(
				"type T = { a: string; (x: number): void; new (): T; "
				"f(): void; get b(): number };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 5);
		}

		SECTION("keyword property names") {
			auto& alias = parse_type_alias(
				"type T = { type: string; if: number; class?: boolean };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 3);
			REQUIRE(get_property(obj, 2).question_mark() != nullptr);
		}

		SECTION("keyword method names") {
			auto& alias = parse_type_alias("type T = { function(): void };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
		}

		SECTION("modifier keywords as property names") {
			auto& alias = parse_type_alias(
				"type T = { readonly: string; public: number; "
				"static(): void };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 3);

			auto& ro = get_property(obj, 0);
			REQUIRE(ro.readonly_keyword() == nullptr);
		}

		SECTION("readonly modifier on keyword-named property") {
			auto& alias = parse_type_alias(
				"type T = { readonly readonly: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.readonly_keyword() != nullptr);
		}

		SECTION("computed entity property name") {
			auto& alias = parse_type_alias(
				"type T = { [Symbol.iterator]: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.name().is_computed());
			const auto* computed = prop.name().computed();
			REQUIRE(computed != nullptr);
			REQUIRE(computed->expression().expression_kind() ==
					tscc::parse::ast::expression_node::kind::member_access);
			auto& access = static_cast<
				const tscc::parse::ast::member_access_expression_node&>(
				computed->expression());
			REQUIRE(access.name()->to_string() == "iterator");
		}

		SECTION("computed method name") {
			auto& alias = parse_type_alias(
				"type T = { [Symbol.iterator](): string };");
			auto& obj = get_object(alias);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj.members()[0].get());
			REQUIRE(method != nullptr);
			REQUIRE(method->name().is_computed());
			const auto* computed = method->name().computed();
			REQUIRE(computed != nullptr);
			REQUIRE(computed->expression().expression_kind() ==
					tscc::parse::ast::expression_node::kind::member_access);
		}

		SECTION("computed literal property name") {
			auto& alias = parse_type_alias(
				"type T = { [\"key\"]: string; [0]: number };");
			auto& obj = get_object(alias);
			REQUIRE(obj.members().size() == 2);

			auto& a = get_property(obj, 0);
			REQUIRE(a.name().is_computed());
			const auto* a_computed = a.name().computed();
			REQUIRE(a_computed != nullptr);
			REQUIRE(a_computed->expression().expression_kind() ==
					tscc::parse::ast::expression_node::kind::literal);

			auto& b = get_property(obj, 1);
			REQUIRE(b.name().is_computed());
			const auto* b_computed = b.name().computed();
			REQUIRE(b_computed != nullptr);
			REQUIRE(b_computed->expression().expression_kind() ==
					tscc::parse::ast::expression_node::kind::literal);
		}

		SECTION("optional computed property") {
			auto& alias = parse_type_alias(
				"type T = { [Symbol.iterator]?: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.name().is_computed());
			REQUIRE(prop.question_mark() != nullptr);
		}

		SECTION("readonly computed property") {
			auto& alias = parse_type_alias(
				"type T = { readonly [Symbol.iterator]: string };");
			auto& obj = get_object(alias);

			auto& prop = get_property(obj, 0);
			REQUIRE(prop.name().is_computed());
			REQUIRE(prop.readonly_keyword() != nullptr);
		}
	}

	SECTION("error cases") {
		SECTION("missing key type in index signature") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { [x: ]: T };"),
				tscc::parse::expected_token);
		}

		SECTION("readonly followed by parens is a method named readonly") {
			auto& alias = parse_type_alias("type T = { readonly (): T };");
			auto* obj = dynamic_cast<const object_type_node*>(&alias.type());
			REQUIRE(obj != nullptr);

			auto* method = dynamic_cast<const method_signature_node*>(
				obj->members()[0].get());
			REQUIRE(method != nullptr);
		}

		SECTION("readonly on method signature") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { readonly f(): T };"),
				tscc::parse::readonly_only_on_property_or_index);
		}

		SECTION("get accessor with parameters") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { get x(v: number): number };"),
				tscc::parse::get_accessor_cannot_have_parameters);
		}

		SECTION("set accessor without parameters") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { set x() };"),
				tscc::parse::set_accessor_must_have_one_parameter);
		}

		SECTION("set accessor with return annotation") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { set x(v: number): void };"),
				tscc::parse::set_accessor_cannot_have_return_type);
		}

		SECTION("unclosed object type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { a: string"),
				tscc::parse::unexpected_end_of_text);
		}
	}
}

TEST_CASE("tuple types", "[parser][type][tuple]") {
	using namespace tscc::parse::ast;

	auto get_tuple = [](const type_node& alias) -> const tuple_type_node& {
		auto* t = dynamic_cast<const tuple_type_node*>(&alias.type());
		REQUIRE(t != nullptr);
		return *t;
	};

	auto get_element = [](const tuple_type_node& tup,
						  size_t i) -> const tuple_element_node& {
		REQUIRE(i < tup.elements().size());
		return *tup.elements()[i];
	};

	SECTION("basic tuple forms") {
		SECTION("empty tuple") {
			auto& t = get_tuple(parse_type_alias("type T = [];"));
			REQUIRE(t.elements().empty());
		}

		SECTION("single element") {
			auto& t = get_tuple(parse_type_alias("type T = [string];"));
			REQUIRE(t.elements().size() == 1);
			auto& e = get_element(t, 0);
			REQUIRE_FALSE(e.is_rest());
			REQUIRE(e.label() == nullptr);
			REQUIRE_FALSE(e.is_optional());
			auto* kw = dynamic_cast<const keyword_type_node*>(&e.type());
			REQUIRE(kw != nullptr);
			REQUIRE(kw->keyword().is<tscc::lex::tokens::string_token>());
		}

		SECTION("two elements") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, number];"));
			REQUIRE(t.elements().size() == 2);
		}

		SECTION("three elements") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, number, boolean];"));
			REQUIRE(t.elements().size() == 3);
		}

		SECTION("nested tuple") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, [number, boolean]];"));
			REQUIRE(t.elements().size() == 2);
			auto& e1 = get_element(t, 1);
			auto* inner = dynamic_cast<const tuple_type_node*>(&e1.type());
			REQUIRE(inner != nullptr);
			REQUIRE(inner->elements().size() == 2);
		}

		SECTION("tuple in union") {
			auto r = test_utils::parse_source(
				"type T = [string] | [number];");
			REQUIRE(r.root != nullptr);
		}

		SECTION("array of tuple") {
			auto& alias = parse_type_alias("type T = [A, B][];");
			auto* arr = dynamic_cast<const array_type_node*>(&alias.type());
			REQUIRE(arr != nullptr);
			auto* inner = dynamic_cast<const tuple_type_node*>(
				&arr->element_type());
			REQUIRE(inner != nullptr);
			REQUIRE(inner->elements().size() == 2);
		}

		SECTION("trailing comma allowed") {
			auto& t = get_tuple(parse_type_alias("type T = [string,];"));
			REQUIRE(t.elements().size() == 1);
		}
	}

	SECTION("type-reference elements (identifiers as types)") {
		SECTION("bare identifier element") {
			auto& t = get_tuple(parse_type_alias("type T = [Foo];"));
			auto& e = get_element(t, 0);
			auto* ref = dynamic_cast<const type_reference_node*>(&e.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 1);
		}

		SECTION("qualified identifier element") {
			auto& t = get_tuple(parse_type_alias("type T = [A.B.C];"));
			auto& e = get_element(t, 0);
			auto* ref = dynamic_cast<const type_reference_node*>(&e.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->name().size() == 3);
		}

		SECTION("generic identifier element") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [Map<string, number>];"));
			auto& e = get_element(t, 0);
			auto* ref = dynamic_cast<const type_reference_node*>(&e.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 2);
		}
	}

	SECTION("rest elements") {
		SECTION("...T[]") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, ...number[]];"));
			REQUIRE(t.elements().size() == 2);
			auto& e = get_element(t, 1);
			REQUIRE(e.is_rest());
			auto* arr = dynamic_cast<const array_type_node*>(&e.type());
			REQUIRE(arr != nullptr);
		}

		SECTION("rest as only element") {
			auto& t = get_tuple(parse_type_alias("type T = [...T[]];"));
			REQUIRE(t.elements().size() == 1);
			REQUIRE(get_element(t, 0).is_rest());
		}
	}

	SECTION("optional elements") {
		SECTION("identifier?") {
			auto& t = get_tuple(parse_type_alias("type T = [A?];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_optional());
			auto* ref = dynamic_cast<const type_reference_node*>(&e.type());
			REQUIRE(ref != nullptr);
		}

		SECTION("keyword?") {
			auto& t = get_tuple(parse_type_alias("type T = [string?];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_optional());
			auto* kw = dynamic_cast<const keyword_type_node*>(&e.type());
			REQUIRE(kw != nullptr);
		}

		SECTION("array?") {
			auto& t = get_tuple(parse_type_alias("type T = [string[]?];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_optional());
			auto* arr = dynamic_cast<const array_type_node*>(&e.type());
			REQUIRE(arr != nullptr);
		}

		SECTION("identifier array?") {
			auto& t = get_tuple(parse_type_alias("type T = [A[]?];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_optional());
			auto* arr = dynamic_cast<const array_type_node*>(&e.type());
			REQUIRE(arr != nullptr);
		}

		SECTION("generic?") {
			auto& t = get_tuple(parse_type_alias("type T = [Map<K, V>?];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_optional());
			auto* ref = dynamic_cast<const type_reference_node*>(&e.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 2);
		}

		SECTION("required after optional") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, number?, boolean?];"));
			REQUIRE(t.elements().size() == 3);
			REQUIRE(!get_element(t, 0).is_optional());
			REQUIRE(get_element(t, 1).is_optional());
			REQUIRE(get_element(t, 2).is_optional());
		}
	}

	SECTION("expression elements") {
		SECTION("union with identifier first") {
			auto& t = get_tuple(parse_type_alias("type T = [A | B];"));
			REQUIRE(t.elements().size() == 1);
			auto* u = dynamic_cast<const union_type_node*>(
				&get_element(t, 0).type());
			REQUIRE(u != nullptr);
			REQUIRE(u->members().size() == 2);
		}

		SECTION("intersection with identifier first") {
			auto& t = get_tuple(parse_type_alias("type T = [A & B];"));
			REQUIRE(t.elements().size() == 1);
			auto* i = dynamic_cast<const intersection_type_node*>(
				&get_element(t, 0).type());
			REQUIRE(i != nullptr);
			REQUIRE(i->members().size() == 2);
		}

		SECTION("union element among others") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [string, A | B, number];"));
			REQUIRE(t.elements().size() == 3);
			auto* u = dynamic_cast<const union_type_node*>(
				&get_element(t, 1).type());
			REQUIRE(u != nullptr);
		}
	}

	SECTION("labeled elements") {
		SECTION("single labeled") {
			auto& t = get_tuple(parse_type_alias("type T = [first: string];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.label() != nullptr);
			REQUIRE(e.label()->is<tscc::lex::tokens::identifier_token>());
			auto* kw = dynamic_cast<const keyword_type_node*>(&e.type());
			REQUIRE(kw != nullptr);
		}

		SECTION("multiple labeled") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [first: string, second: number];"));
			REQUIRE(t.elements().size() == 2);
			REQUIRE(get_element(t, 0).label() != nullptr);
			REQUIRE(get_element(t, 1).label() != nullptr);
		}

		SECTION("labeled optional") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [name?: string];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.label() != nullptr);
			REQUIRE(e.is_optional());
		}

		SECTION("labeled rest") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [...args: string[]];"));
			auto& e = get_element(t, 0);
			REQUIRE(e.is_rest());
			REQUIRE(e.label() != nullptr);
		}

		SECTION("mixed labeled and bare") {
			auto& t = get_tuple(parse_type_alias(
				"type T = [first: string, number, third: boolean];"));
			REQUIRE(t.elements().size() == 3);
			REQUIRE(get_element(t, 0).label() != nullptr);
			REQUIRE(get_element(t, 1).label() == nullptr);
			REQUIRE(get_element(t, 2).label() != nullptr);
		}
	}

	SECTION("error cases") {
		SECTION("unclosed") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [string"),
				tscc::parse::unexpected_end_of_text);
		}

		SECTION("missing separator") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [string number];"),
				tscc::parse::expected_token);
		}

		SECTION("double question") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [A??];"),
				tscc::parse::expected_token);
		}

		SECTION("question after labeled element type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [a: string?];"),
				tscc::parse::labeled_tuple_element_question_after_type);
		}

		SECTION("question after labeled union type") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [a: string | number?];"),
				tscc::parse::labeled_tuple_element_question_after_type);
		}

		SECTION("question on rest element") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [...A[]?];"),
				tscc::parse::rest_element_type_must_be_array);
		}

		SECTION("question on bare rest reference") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [...A?];"),
				tscc::parse::rest_element_type_must_be_array);
		}

		SECTION("question on labeled rest element") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [...a?: string[]];"),
				tscc::parse::tuple_member_cannot_be_optional_and_rest);
		}

		SECTION("question on labeled rest element type") {
			// Microsoft reports TS2574 first (the optional wrapper makes
			// the rest type non-array), then TS5086.
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [...a: string?];"),
				tscc::parse::rest_element_type_must_be_array);
		}

		SECTION("question after line break is not optional") {
			// Microsoft's postfix loop exits on a preceding line break, so
			// the `?` lands on the tuple separator position.
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = [string\n?];"),
				tscc::parse::expected_token);
		}
	}
}

TEST_CASE("indexed access, mapped and template literal types",
		  "[parser][type]") {
	using tscc::parse::ast::type_definition;

	SECTION("indexed access") {
		SECTION("type T = Foo[\"bar\"];") {
			auto& node = parse_type_alias("type T = Foo[\"bar\"];");

			auto* idx = dynamic_cast<
				const tscc::parse::ast::indexed_access_type_node*>(
				&node.type());
			REQUIRE(idx != nullptr);
			REQUIRE(idx->type_kind() == type_definition::kind::indexed_access);

			auto* obj =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&idx->object_type());
			REQUIRE(obj != nullptr);
			REQUIRE(obj->name()[0].value() == "Foo");

			REQUIRE(idx->index_type().type_kind() ==
					type_definition::kind::literal);
		}

		SECTION("type T = A[B][C]; (chained)") {
			auto& node = parse_type_alias("type T = A[B][C];");

			auto* outer = dynamic_cast<
				const tscc::parse::ast::indexed_access_type_node*>(
				&node.type());
			REQUIRE(outer != nullptr);
			REQUIRE(outer->object_type().type_kind() ==
					type_definition::kind::indexed_access);

			auto& inner = static_cast<
				const tscc::parse::ast::indexed_access_type_node&>(
				outer->object_type());
			REQUIRE(inner.object_type().type_kind() ==
					type_definition::kind::reference);
			REQUIRE(inner.index_type().type_kind() ==
					type_definition::kind::reference);
		}

		SECTION("type T = A[B][]; (array of indexed access)") {
			auto& node = parse_type_alias("type T = A[B][];");

			auto* arr = dynamic_cast<const tscc::parse::ast::array_type_node*>(
				&node.type());
			REQUIRE(arr != nullptr);
			REQUIRE(arr->element_type().type_kind() ==
					type_definition::kind::indexed_access);
		}

		SECTION("type T = A[keyof A];") {
			auto& node = parse_type_alias("type T = A[keyof A];");

			auto* idx = dynamic_cast<
				const tscc::parse::ast::indexed_access_type_node*>(
				&node.type());
			REQUIRE(idx != nullptr);
			REQUIRE(idx->index_type().type_kind() ==
					type_definition::kind::type_operator);
		}

		SECTION("type T = A[B | C];") {
			auto& node = parse_type_alias("type T = A[B | C];");

			auto* idx = dynamic_cast<
				const tscc::parse::ast::indexed_access_type_node*>(
				&node.type());
			REQUIRE(idx != nullptr);
			REQUIRE(idx->index_type().type_kind() ==
					type_definition::kind::union_kind);
		}

		SECTION("unterminated index is an error") {
			REQUIRE_THROWS_AS(test_utils::parse_source("type T = A[B;"),
							  tscc::parse::expected_token);
		}
	}

	SECTION("mapped types") {
		SECTION("type T = { [K in Keys]: boolean };") {
			auto& node =
				parse_type_alias("type T = { [K in Keys]: boolean };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->type_kind() == type_definition::kind::mapped);
			REQUIRE(!mapped->readonly_sign());
			REQUIRE(!mapped->readonly_keyword());
			REQUIRE(mapped->key_name()->to_string() == "K");
			REQUIRE(mapped->constraint().type_kind() ==
					type_definition::kind::reference);
			REQUIRE(mapped->name_type() == nullptr);
			REQUIRE(!mapped->question());
			REQUIRE(mapped->value_type() != nullptr);
			REQUIRE(mapped->value_type()->type_kind() ==
					type_definition::kind::keyword);
		}

		SECTION("type T = { readonly [K in Keys]?: V };") {
			auto& node =
				parse_type_alias("type T = { readonly [K in Keys]?: V };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(!mapped->readonly_sign());
			REQUIRE(mapped->readonly_keyword());
			REQUIRE(mapped->question());
			REQUIRE(!mapped->question_sign());
			REQUIRE(mapped->value_type() != nullptr);
		}

		SECTION("type T = { +readonly [K in Keys]+?: V };") {
			auto& node =
				parse_type_alias("type T = { +readonly [K in Keys]+?: V };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->readonly_sign());
			REQUIRE(mapped->readonly_keyword());
			REQUIRE(mapped->question_sign());
			REQUIRE(mapped->question());
		}

		SECTION("type T = { -readonly [K in Keys]-?: V };") {
			auto& node =
				parse_type_alias("type T = { -readonly [K in Keys]-?: V };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->readonly_sign());
			REQUIRE(mapped->question_sign());
		}

		SECTION("type T = { [K in Keys as Other]: V };") {
			auto& node =
				parse_type_alias("type T = { [K in Keys as Other]: V };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->name_type() != nullptr);
			REQUIRE(mapped->name_type()->type_kind() ==
					type_definition::kind::reference);
		}

		SECTION("type T = { [K in Keys] }; (no value type)") {
			auto& node = parse_type_alias("type T = { [K in Keys] };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->value_type() == nullptr);
			REQUIRE(!mapped->question());
		}

		SECTION("trailing semicolon inside the braces") {
			auto& node = parse_type_alias("type T = { [K in Keys]: V; };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
		}

		SECTION("keyof constraint with indexed access value") {
			auto& node =
				parse_type_alias("type T = { [K in keyof O]: O[K] };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->constraint().type_kind() ==
					type_definition::kind::type_operator);
			REQUIRE(mapped->value_type()->type_kind() ==
					type_definition::kind::indexed_access);
		}

		SECTION("member after mapped member is TS7061") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { [K in Keys]: V; a: string };"),
				tscc::parse::mapped_type_may_not_declare_properties);
		}

		SECTION("member before mapped member is TS7061") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { a: string; [K in Keys]: V };"),
				tscc::parse::mapped_type_may_not_declare_properties);
		}

		SECTION("same-line token after mapped member expects ';'") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { [K in Keys]: V a };"),
				tscc::parse::expected_token);
		}

		SECTION("comma after mapped member expects ';'") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { [K in Keys]: V, a: string };"),
				tscc::parse::expected_token);
		}

		SECTION("+readonly commits the mapped path: 'in' expected") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { +readonly [K]: V };"),
				tscc::parse::expected_token);
		}

		SECTION("+readonly commits the mapped path: '[' expected") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { +readonly K };"),
				tscc::parse::expected_token);
		}

		SECTION("sign without readonly is TS1131") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { +static [K in string]: 1 };"),
				tscc::parse::property_or_signature_expected);
		}

		SECTION("sign after readonly is TS1131") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { readonly +readonly [K in string]: 1 };"),
				tscc::parse::property_or_signature_expected);
		}

		SECTION("sign must be followed by '?' after the bracket") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source("type T = { [K in Keys]+: V };"),
				tscc::parse::expected_token);
		}

		SECTION("non-identifier mapped key is TS1003") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"type T = { +readonly [1 in string]: 1 };"),
				tscc::parse::identifier_expected);
		}

		SECTION("mapped member in an interface is TS1169") {
			REQUIRE_THROWS_AS(
				test_utils::parse_source(
					"interface I { [K in \"a\" | \"b\"]: number }"),
				tscc::parse::
					computed_property_name_in_interface_must_be_literal);
		}

		SECTION("nested object type inside an interface may be mapped") {
			auto r = test_utils::parse_source(
				"interface I { a: { [K in Keys]: V } }");
			REQUIRE(r.root != nullptr);
		}
	}

	SECTION("template literal types") {
		SECTION("type T = `hello`;") {
			auto& node = parse_type_alias("type T = `hello`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(tmpl->type_kind() ==
					type_definition::kind::template_literal);
			REQUIRE(tmpl->start());
			REQUIRE(tmpl->head());
			REQUIRE(tmpl->spans().empty());
			REQUIRE(tmpl->end());
		}

		SECTION("type T = ``; (empty)") {
			auto& node = parse_type_alias("type T = ``;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(!tmpl->head());
			REQUIRE(tmpl->spans().empty());
		}

		SECTION("type T = `a${string}b`;") {
			auto& node = parse_type_alias("type T = `a${string}b`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(tmpl->head());
			REQUIRE(tmpl->spans().size() == 1);
			REQUIRE(tmpl->spans()[0].type->type_kind() ==
					type_definition::kind::keyword);
			REQUIRE(tmpl->spans()[0].literal);
		}

		SECTION("type T = `${A}${B}`; (adjacent substitutions)") {
			auto& node = parse_type_alias("type T = `${A}${B}`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(!tmpl->head());
			REQUIRE(tmpl->spans().size() == 2);
			REQUIRE(!tmpl->spans()[0].literal);
			REQUIRE(!tmpl->spans()[1].literal);
			REQUIRE(tmpl->spans()[0].type->type_kind() ==
					type_definition::kind::reference);
		}

		SECTION("type T = `x${`y${C}`}z`; (nested template)") {
			auto& node = parse_type_alias("type T = `x${`y${C}`}z`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(tmpl->spans().size() == 1);
			REQUIRE(tmpl->spans()[0].type->type_kind() ==
					type_definition::kind::template_literal);
		}

		SECTION("union of templates") {
			auto& node =
				parse_type_alias("type T = `a${string}` | `b${string}`;");

			auto* u = dynamic_cast<const tscc::parse::ast::union_type_node*>(
				&node.type());
			REQUIRE(u != nullptr);
		}

		SECTION("template as mapped name type") {
			auto& node = parse_type_alias(
				"type T = { [K in Keys as `get${string}`]: V };");

			auto* mapped =
				dynamic_cast<const tscc::parse::ast::mapped_type_node*>(
					&node.type());
			REQUIRE(mapped != nullptr);
			REQUIRE(mapped->name_type() != nullptr);
			REQUIRE(mapped->name_type()->type_kind() ==
					type_definition::kind::template_literal);
		}

		SECTION("multiline template chunk") {
			auto& node = parse_type_alias("type T = `line1\nline2 ${string}`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(tmpl->spans().size() == 1);
		}

		SECTION("object type inside a substitution") {
			auto& node = parse_type_alias("type T = `${{ a: string }}`;");

			auto* tmpl = dynamic_cast<
				const tscc::parse::ast::template_literal_type_node*>(
				&node.type());
			REQUIRE(tmpl != nullptr);
			REQUIRE(tmpl->spans().size() == 1);
			REQUIRE(tmpl->spans()[0].type->type_kind() ==
					type_definition::kind::object);
		}
	}

	SECTION("nested generic close splitting") {
		SECTION("type T = Array<Array<string>>;") {
			auto& node = parse_type_alias("type T = Array<Array<string>>;");

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 1);
			REQUIRE(ref->type_arguments()[0]->type_kind() ==
					type_definition::kind::reference);

			auto& inner =
				static_cast<const tscc::parse::ast::type_reference_node&>(
					*ref->type_arguments()[0]);
			REQUIRE(inner.type_arguments().size() == 1);
			REQUIRE(inner.type_arguments()[0]->type_kind() ==
					type_definition::kind::keyword);
		}

		SECTION("type T = Array<Array<Array<string>>>;") {
			auto& node =
				parse_type_alias("type T = Array<Array<Array<string>>>;");

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 1);
		}

		SECTION("type T = Map<string, Array<Array<number>>>;") {
			auto& node = parse_type_alias(
				"type T = Map<string, Array<Array<number>>>;");

			auto* ref =
				dynamic_cast<const tscc::parse::ast::type_reference_node*>(
					&node.type());
			REQUIRE(ref != nullptr);
			REQUIRE(ref->type_arguments().size() == 2);
		}

		SECTION("type A<T>= T; (>= splits at the parameter list)") {
			auto& node = parse_type_alias("type A<T>= T;");

			REQUIRE(node.type_parameters().size() == 1);
			REQUIRE(node.type().type_kind() ==
					type_definition::kind::reference);
		}

		SECTION("type A<T extends Array<string>>= T; (>>= split)") {
			auto& node =
				parse_type_alias("type A<T extends Array<string>>= T;");

			REQUIRE(node.type_parameters().size() == 1);
			REQUIRE(node.type().type_kind() ==
					type_definition::kind::reference);
		}

		SECTION("interface heritage with nested generics") {
			auto r = test_utils::parse_source(
				"interface I extends Map<string, Array<number>> {}");
			REQUIRE(r.root != nullptr);
		}
	}

	SECTION("conditionals restore inside nested positions") {
		SECTION("object member annotation inside an extends clause") {
			auto r = test_utils::parse_source(
				"type E<T> = T extends { a: T extends string ? 1 : 0 } ? 1 "
				": 0;");
			REQUIRE(r.root != nullptr);
		}

		SECTION("tuple element inside an extends clause") {
			auto r = test_utils::parse_source(
				"type F<T> = T extends [T extends string ? 1 : 0] ? 1 : 0;");
			REQUIRE(r.root != nullptr);
		}

		SECTION("type argument inside an extends clause") {
			auto r = test_utils::parse_source(
				"type G<T> = T extends Record<string, T extends string ? 1 "
				": 0> ? 1 : 0;");
			REQUIRE(r.root != nullptr);
		}

		SECTION("return type binds the conditional greedily") {
			// `T extends () => T extends string ? 1 : 0 ? A : B` — the
			// inner conditional is part of the return type; the outer
			// `? A : B` belongs to the enclosing conditional.
			auto r = test_utils::parse_source(
				"type R<T> = T extends () => T extends string ? 1 : 0 ? "
				"true : false;");
			REQUIRE(r.root != nullptr);
		}

		SECTION("indexed access index restores conditionals") {
			auto r = test_utils::parse_source(
				"type H<T> = T extends A[B extends C ? \"x\" : \"y\"] ? 1 "
				": 0;");
			REQUIRE(r.root != nullptr);
		}
	}
}

#include <tscparse/ast/binding_pattern.hpp>
#include <tscparse/error/destructuring_pattern_expected.hpp>

TEST_CASE("destructuring parameters in function types",
		  "[parser][type][destructuring]") {
	using tscc::parse::ast::binding_pattern;

	SECTION("object pattern re-read from the object type cover") {
		auto* fn = dynamic_cast<const tscc::parse::ast::function_type_node*>(
			&parse_type_alias("type F = ({a, b: c}: T) => void;").type());
		REQUIRE(fn != nullptr);
		REQUIRE(fn->parameters().size() == 1);
		auto& param = *fn->parameters()[0];
		REQUIRE(param.pattern() != nullptr);
		REQUIRE(param.pattern()->pattern_kind() ==
				binding_pattern::kind::object);
		REQUIRE(param.pattern()->elements().size() == 2);
		auto& shorthand = param.pattern()->elements()[0];
		REQUIRE(shorthand.target->is_identifier());
		REQUIRE(shorthand.target->identifier()->to_string() == "a");
		auto& renamed = param.pattern()->elements()[1];
		REQUIRE(renamed.name.has_value());
		REQUIRE(renamed.target->identifier()->to_string() == "c");
		REQUIRE(param.type() != nullptr);
	}

	SECTION("tuple cover with nesting and rest") {
		auto* fn = dynamic_cast<const tscc::parse::ast::function_type_node*>(
			&parse_type_alias("type F = ([x, {y}, ...zs]: T) => void;")
				 .type());
		REQUIRE(fn != nullptr);
		auto* pattern = fn->parameters()[0]->pattern();
		REQUIRE(pattern != nullptr);
		REQUIRE(pattern->pattern_kind() == binding_pattern::kind::array);
		REQUIRE(pattern->elements().size() == 3);
		REQUIRE_FALSE(pattern->elements()[1].target->is_identifier());
		REQUIRE(pattern->elements()[1].target->pattern()->parent() ==
				pattern);
		REQUIRE(pattern->elements()[2].ellipsis);
	}

	SECTION("further parameters after the pattern") {
		auto* fn = dynamic_cast<const tscc::parse::ast::function_type_node*>(
			&parse_type_alias("type F = ({a}: T, b: string) => void;")
				 .type());
		REQUIRE(fn != nullptr);
		REQUIRE(fn->parameters().size() == 2);
		REQUIRE(fn->parameters()[0]->pattern() != nullptr);
		REQUIRE(fn->parameters()[1]->name().value() == "b");
	}

	SECTION("parenthesized object type stays a type") {
		auto& alias = parse_type_alias("type F = ({a: string});");
		REQUIRE(alias.type().type_kind() ==
				tscc::parse::ast::type_definition::kind::object);
	}

	SECTION("optional members keep the parenthesized reading") {
		// `{a?: T}` admits no pattern reading, so the `:` is TS1005.
		REQUIRE_THROWS_AS(
			test_utils::parse_source("type F = ({a?: T}: U) => void;"),
			tscc::parse::expected_token);
	}

	SECTION("tuple rest not last is TS2462") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("type F = ([...a, b]: T) => void;"),
			tscc::parse::rest_element_must_be_last);
	}
}

#include <tscparse/error/trailing_comma_not_allowed.hpp>

TEST_CASE("trailing commas in generic lists", "[parser][type]") {
	SECTION("type parameter lists allow a trailing comma") {
		REQUIRE_NOTHROW(test_utils::parse_source("class C<T,> { v?: T }"));
		REQUIRE_NOTHROW(
			test_utils::parse_source("const pick = <T,>(xs: T[]) => xs[0];"));
	}

	SECTION("type argument lists reject a trailing comma (TS1009)") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const a: Array<number,> = [];"),
			tscc::parse::trailing_comma_not_allowed);
	}
}

#include <tscparse/error/parameter_initializer_errors.hpp>

TEST_CASE("pattern parameters in type position, Microsoft-equivalent",
		  "[parser][type][speculation]") {
	SECTION("pattern defaults parse and report TS2371") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source(
				"type F = ({ a = 1 }: { a?: number }) => void;"),
			tscc::parse::parameter_initializer_only_in_implementation);
		REQUIRE_THROWS_AS(
			test_utils::parse_source("type H = ([x = 2]: number[]) => void;"),
			tscc::parse::parameter_initializer_only_in_implementation);
	}

	SECTION("object rest parameters parse in function types") {
		auto* fn = dynamic_cast<const tscc::parse::ast::function_type_node*>(
			&parse_type_alias("type G = ({ ...rest }: object) => void;")
				 .type());
		REQUIRE(fn != nullptr);
		auto* pattern = fn->parameters()[0]->pattern();
		REQUIRE(pattern != nullptr);
		REQUIRE(pattern->elements().size() == 1);
		REQUIRE(pattern->elements()[0].ellipsis);
	}

	SECTION("rolled-back patterns leave no phantom grammar errors") {
		// `[...A, B]` is a rest-not-last PATTERN but a fine TUPLE; the
		// deferred TS2462 must vanish with the abandoned reading.
		auto& alias = parse_type_alias("type X = ([...A[], B]);");
		REQUIRE(alias.type().type_kind() ==
				tscc::parse::ast::type_definition::kind::tuple);
	}

	SECTION("bare pattern parameter committed by the arrow") {
		auto* fn = dynamic_cast<const tscc::parse::ast::function_type_node*>(
			&parse_type_alias("type Y = ({ a }) => void;").type());
		REQUIRE(fn != nullptr);
		REQUIRE(fn->parameters()[0]->pattern() != nullptr);
	}
}
