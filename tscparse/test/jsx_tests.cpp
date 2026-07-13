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
#include <tsclex/error/no_jsx_closing_tag.hpp>
#include <tscparse/ast/expression/arrow_function_expression_node.hpp>
#include <tscparse/ast/expression/jsx_expression_node.hpp>
#include <tscparse/ast/statement/expression_statement_node.hpp>
#include <tscparse/ast/statement/variable_statement_node.hpp>
#include "test_helpers.hpp"

using tscc::parse::ast::expression_node;
using tscc::parse::ast::jsx_element_expression_node;

namespace {

const jsx_element_expression_node& parse_jsx(const std::string& input) {
	auto& stmt = test_utils::parse_tsx_node<
		tscc::parse::ast::expression_statement_node>(input);
	REQUIRE(stmt.expression().expression_kind() ==
			expression_node::kind::jsx_element);
	return static_cast<const jsx_element_expression_node&>(stmt.expression());
}

}  // namespace

TEST_CASE("JSX elements", "[parser][jsx]") {
	SECTION("element with text child") {
		auto& element = parse_jsx("<div>Hello</div>;");
		REQUIRE_FALSE(element.is_fragment());
		REQUIRE_FALSE(element.is_self_closing());
		REQUIRE(element.start_token()->to_string() == "<div");
		REQUIRE(element.children().size() == 1);
		REQUIRE(element.children()[0].text->to_string() == "Hello");
		REQUIRE(element.close_token());
	}

	SECTION("self-closing element with attributes") {
		auto& element = parse_jsx(
			"<input type=\"text\" disabled value={current} />;");
		REQUIRE(element.is_self_closing());
		REQUIRE(element.attributes().size() == 3);
		auto& type = element.attributes()[0];
		REQUIRE(type.name->to_string() == "type");
		REQUIRE(type.value->to_string() == "\"text\"");
		auto& flag = element.attributes()[1];
		REQUIRE(flag.name->to_string() == "disabled");
		REQUIRE_FALSE(flag.value);
		REQUIRE(flag.expression == nullptr);
		auto& value = element.attributes()[2];
		REQUIRE(value.expression != nullptr);
		REQUIRE(value.expression->expression_kind() ==
				expression_node::kind::identifier);
	}

	SECTION("spread attributes") {
		auto& element = parse_jsx("<div {...props} id=\"x\" />;");
		REQUIRE(element.attributes().size() == 2);
		auto& spread = element.attributes()[0];
		REQUIRE_FALSE(spread.name);
		REQUIRE(spread.ellipsis);
		REQUIRE(spread.expression != nullptr);
		REQUIRE(element.attributes()[1].name->to_string() == "id");
	}

	SECTION("nested elements and expression children") {
		auto& element = parse_jsx(
			"<ul>{items.map(item => <li key={item}>{item}</li>)}</ul>;");
		REQUIRE(element.children().size() == 1);
		auto& container = element.children()[0];
		REQUIRE(container.expression != nullptr);
		REQUIRE(container.expression->expression_kind() ==
				expression_node::kind::call);
	}

	SECTION("mixed text and containers") {
		auto& element = parse_jsx("<p>Total {count} items {}</p>;");
		REQUIRE(element.children().size() == 4);
		REQUIRE(element.children()[0].text);
		REQUIRE(element.children()[1].expression != nullptr);
		REQUIRE(element.children()[2].text);
		// `{}` is a legal empty container.
		REQUIRE(element.children()[3].expression_open);
		REQUIRE(element.children()[3].expression == nullptr);
	}

	SECTION("fragments") {
		auto& element = parse_jsx("<>one<b>two</b></>;");
		REQUIRE(element.is_fragment());
		REQUIRE(element.children().size() == 2);
		REQUIRE(element.children()[1].element != nullptr);
		REQUIRE(element.children()[1].element->parent() == &element);
	}

	SECTION("member-expression element names") {
		auto& element = parse_jsx("<Foo.Bar attr=\"1\"></Foo.Bar>;");
		REQUIRE(element.start_token()->to_string() == "<Foo.Bar");
	}

	SECTION("JSX in expression positions") {
		auto& node = test_utils::parse_tsx_node<
			tscc::parse::ast::variable_statement_node>(
			"const view = cond ? <a href={url}>go</a> : <span>stay</span>;");
		REQUIRE(node.declarators()[0].initializer != nullptr);
	}

	SECTION("mismatched closing tag is TS17008 (from the lexer)") {
		REQUIRE_THROWS_AS(
			test_utils::parse_tsx_source("<div><span>hi</div>;"),
			tscc::lex::no_jsx_closing_tag);
	}

	SECTION("mismatched fragment close is TS17015") {
		REQUIRE_THROWS_AS(test_utils::parse_tsx_source("<>text</div>;"),
						  tscc::lex::no_jsx_fragment_closing_tag);
	}

	SECTION("generic arrows in tsx need the comma or constraint") {
		auto r = test_utils::parse_tsx_source(
			"const pick = <T,>(xs: T[]) => xs[0];");
		REQUIRE(r.root->children().size() == 1);
	}
}

TEST_CASE("whole-file .tsx component", "[parser][jsx][integration]") {
	static const char source[] = R"tsx(
import { useState } from "react";

type Props = { items: string[]; onPick?: (item: string) => void };

export function Picker({ items, onPick = () => {} }: Props) {
  const [active, setActive] = useState<string | null>(null);
  return (
    <>
      <ul className="picker" data-count={items.length}>
        {items.map(item => (
          <li key={item} onClick={() => { setActive(item); onPick(item); }}>
            {active === item ? <b>{item}</b> : item}
          </li>
        ))}
      </ul>
      {active && <footer>Selected: {active}</footer>}
    </>
  );
}
)tsx";
	auto r = test_utils::parse_tsx_source(source);
	REQUIRE(r.root->children().size() == 3);
}
