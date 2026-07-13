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
#include <tsclex/tokens/const_token.hpp>
#include <tsclex/tokens/let_token.hpp>
#include <tsclex/tokens/var_token.hpp>
#include <tscparse/ast/expression/arrow_function_expression_node.hpp>
#include <tscparse/ast/expression/call_expression_node.hpp>
#include <tscparse/ast/expression/conditional_expression_node.hpp>
#include <tscparse/ast/expression/expression_node.hpp>
#include <tscparse/ast/statement/block_statement_node.hpp>
#include <tscparse/ast/statement/expression_statement_node.hpp>
#include <tscparse/ast/statement/if_statement_node.hpp>
#include <tscparse/ast/statement/jump_statement_nodes.hpp>
#include <tscparse/ast/statement/loop_statement_nodes.hpp>
#include <tscparse/ast/statement/switch_statement_node.hpp>
#include <tscparse/ast/statement/try_statement_node.hpp>
#include <tscparse/ast/statement/variable_statement_node.hpp>
#include <tscparse/error/async_modifier_in_ambient_context.hpp>
#include <tscparse/error/catch_or_finally_expected.hpp>
#include <tscparse/error/declaration_or_statement_expected.hpp>
#include <tscparse/error/expected_token.hpp>
#include <tscparse/error/expression_expected.hpp>
#include <tscparse/error/jump_statement_errors.hpp>
#include "test_helpers.hpp"

using tscc::parse::ast::statement_node;

template <typename Node>
static const Node& parse_statement(const std::string& input) {
	return test_utils::parse_node<Node>(input);
}

TEST_CASE("variable statements", "[parser][statement]") {
	SECTION("let with initializer") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"let a = 1;");
		REQUIRE(node.keyword().is<tscc::lex::tokens::let_token>());
		REQUIRE(node.declarators().size() == 1);
		REQUIRE(node.declarators()[0].name->to_string() == "a");
		REQUIRE(node.declarators()[0].initializer != nullptr);
		REQUIRE(node.declarators()[0].type == nullptr);
	}

	SECTION("const with annotation and initializer") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const x: string = \"s\";");
		REQUIRE(node.keyword().is<tscc::lex::tokens::const_token>());
		REQUIRE(node.declarators()[0].type != nullptr);
		REQUIRE(node.declarators()[0].initializer != nullptr);
	}

	SECTION("var with multiple declarators") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"var a, b = 2, c: number;");
		REQUIRE(node.keyword().is<tscc::lex::tokens::var_token>());
		REQUIRE(node.declarators().size() == 3);
		REQUIRE(node.declarators()[0].initializer == nullptr);
		REQUIRE(node.declarators()[1].initializer != nullptr);
		REQUIRE(node.declarators()[2].type != nullptr);
	}

	SECTION("definite assignment assertion") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"let a!: number;");
		REQUIRE(node.declarators()[0].exclamation);
		REQUIRE(node.declarators()[0].type != nullptr);
	}

	SECTION("ASI ends the statement at a line break") {
		auto r = test_utils::parse_source("let a = 1\nfoo()");
		REQUIRE(r.root->children().size() == 2);
	}

	SECTION("annotation continues across a line break") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"let a\n= 5;");
		REQUIRE(node.declarators()[0].initializer != nullptr);
	}

	SECTION("declarator list continues after a comma across lines") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"let a,\nb;");
		REQUIRE(node.declarators().size() == 2);
	}

	SECTION("let as an identifier expression") {
		auto& stmt =
			parse_statement<tscc::parse::ast::expression_statement_node>(
				"let = 5;");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::assignment);
	}

	SECTION("let as a call target") {
		auto& stmt =
			parse_statement<tscc::parse::ast::expression_statement_node>(
				"let(5);");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
	}
}

TEST_CASE("blocks and simple statements", "[parser][statement]") {
	SECTION("block with statements") {
		auto& node = parse_statement<tscc::parse::ast::block_statement_node>(
			"{ let a = 1; foo(); }");
		REQUIRE(node.statements().size() == 2);
	}

	SECTION("nested blocks") {
		auto& node = parse_statement<tscc::parse::ast::block_statement_node>(
			"{ { } }");
		REQUIRE(node.statements().size() == 1);
	}

	SECTION("empty statement") {
		auto& node =
			parse_statement<tscc::parse::ast::empty_statement_node>(";");
		REQUIRE(node.statement_kind() == statement_node::kind::empty);
	}

	SECTION("debugger statement") {
		auto& node =
			parse_statement<tscc::parse::ast::debugger_statement_node>(
				"debugger;");
		REQUIRE(node.statement_kind() == statement_node::kind::debugger);
	}

	SECTION("interface declarations are legal in blocks") {
		auto& node = parse_statement<tscc::parse::ast::block_statement_node>(
			"{ interface I { a: string } type T = I; }");
		REQUIRE(node.statements().size() == 2);
	}
}

TEST_CASE("if statements", "[parser][statement]") {
	SECTION("if without else") {
		auto& node = parse_statement<tscc::parse::ast::if_statement_node>(
			"if (ready) start();");
		REQUIRE(node.else_statement() == nullptr);
		REQUIRE(node.then_statement().statement_kind() ==
				statement_node::kind::expression_statement);
	}

	SECTION("if / else if / else chain") {
		auto& node = parse_statement<tscc::parse::ast::if_statement_node>(
			"if (a) x(); else if (b) y(); else z();");
		REQUIRE(node.else_statement() != nullptr);
		REQUIRE(node.else_statement()->statement_kind() ==
				statement_node::kind::if_statement);
	}

	SECTION("block bodies") {
		auto& node = parse_statement<tscc::parse::ast::if_statement_node>(
			"if (a) { x(); } else { y(); }");
		REQUIRE(node.then_statement().statement_kind() ==
				statement_node::kind::block);
		REQUIRE(node.else_statement()->statement_kind() ==
				statement_node::kind::block);
	}

	SECTION("missing parens is TS1005") {
		REQUIRE_THROWS_AS(test_utils::parse_source("if a) x();"),
						  tscc::parse::expected_token);
	}

	SECTION("a second else is TS1128, from the enclosing scope") {
		// The if completes as its else body is accepted; the stray
		// `else` falls to the scope dispatch, matching Microsoft.
		REQUIRE_THROWS_AS(
			test_utils::parse_source("if (a) x(); else y(); else z();"),
			tscc::parse::declaration_or_statement_expected);
	}
}

TEST_CASE("loops", "[parser][statement]") {
	SECTION("while") {
		auto& node = parse_statement<tscc::parse::ast::while_statement_node>(
			"while (go) step();");
		REQUIRE(node.body().statement_kind() ==
				statement_node::kind::expression_statement);
	}

	SECTION("do-while with semicolon") {
		auto& node = parse_statement<tscc::parse::ast::do_statement_node>(
			"do step(); while (go);");
		REQUIRE(node.body().statement_kind() ==
				statement_node::kind::expression_statement);
	}

	SECTION("do-while without semicolon") {
		auto r = test_utils::parse_source("do step(); while (go) next()");
		REQUIRE(r.root->children().size() == 2);
	}

	SECTION("classic for") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (let i = 0; i < 10; i++) work(i);");
		REQUIRE(node.statement_kind() == statement_node::kind::for_statement);
		REQUIRE(node.initializer() != nullptr);
		REQUIRE(node.condition() != nullptr);
		REQUIRE(node.update() != nullptr);
	}

	SECTION("for with empty head") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (;;) spin();");
		REQUIRE(node.initializer() == nullptr);
		REQUIRE(node.condition() == nullptr);
		REQUIRE(node.update() == nullptr);
	}

	SECTION("for-in") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (const k in obj) use(k);");
		REQUIRE(node.statement_kind() ==
				statement_node::kind::for_in_statement);
		REQUIRE(node.source() != nullptr);
	}

	SECTION("for-of") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (const item of list) use(item);");
		REQUIRE(node.statement_kind() ==
				statement_node::kind::for_of_statement);
	}

	SECTION("for-of with an expression target") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (x of list) use(x);");
		REQUIRE(node.statement_kind() ==
				statement_node::kind::for_of_statement);
	}

	SECTION("in operator is legal inside the for condition") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (let i = 0; \"k\" in obj; i++) work();");
		REQUIRE(node.statement_kind() == statement_node::kind::for_statement);
	}

	SECTION("break and continue are legal in loop bodies") {
		auto r = test_utils::parse_source(
			"for (;;) { if (a) break; if (b) continue; }");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("labeled loop with targeted break") {
		auto& node = parse_statement<tscc::parse::ast::labeled_statement_node>(
			"outer: for (;;) break outer;");
		REQUIRE(node.label()->to_string() == "outer");
		REQUIRE(node.statement().statement_kind() ==
				statement_node::kind::for_statement);
	}
}

TEST_CASE("switch statements", "[parser][statement]") {
	SECTION("cases with default") {
		auto& node = parse_statement<tscc::parse::ast::switch_statement_node>(
			"switch (v) { case 1: a(); break; case 2: b(); break; default: "
			"c(); }");
		REQUIRE(node.clauses().size() == 3);
		REQUIRE(node.clauses()[0].test != nullptr);
		REQUIRE(node.clauses()[0].statements.size() == 2);
		REQUIRE(node.clauses()[2].test == nullptr);
	}

	SECTION("empty switch") {
		auto& node = parse_statement<tscc::parse::ast::switch_statement_node>(
			"switch (v) { }");
		REQUIRE(node.clauses().empty());
	}

	SECTION("statement before the first clause is an error") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("switch (v) { a(); }"),
			tscc::parse::expected_token);
	}
}

TEST_CASE("try statements", "[parser][statement]") {
	SECTION("try-catch with binding") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { risky(); } catch (e) { handle(e); }");
		REQUIRE(node.catch_block() != nullptr);
		REQUIRE(node.catch_binding());
		REQUIRE(node.finally_block() == nullptr);
	}

	SECTION("optional catch binding") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { risky(); } catch { recover(); }");
		REQUIRE(node.catch_block() != nullptr);
		REQUIRE(!node.catch_binding());
	}

	SECTION("catch binding annotation") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { risky(); } catch (e: unknown) { }");
		REQUIRE(node.catch_type() != nullptr);
	}

	SECTION("try-finally") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { risky(); } finally { cleanup(); }");
		REQUIRE(node.catch_block() == nullptr);
		REQUIRE(node.finally_block() != nullptr);
	}

	SECTION("try-catch-finally") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { } catch { } finally { }");
		REQUIRE(node.catch_block() != nullptr);
		REQUIRE(node.finally_block() != nullptr);
	}

	SECTION("missing catch and finally is TS1472") {
		REQUIRE_THROWS_AS(test_utils::parse_source("try { } foo();"),
						  tscc::parse::catch_or_finally_expected);
	}
}

TEST_CASE("jump statements", "[parser][statement]") {
	SECTION("throw") {
		auto& node = parse_statement<tscc::parse::ast::throw_statement_node>(
			"throw new Error(\"boom\");");
		REQUIRE(node.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::new_expr);
	}

	SECTION("throw with a line break is TS1109") {
		REQUIRE_THROWS_AS(test_utils::parse_source("throw\nerr;"),
						  tscc::parse::expression_expected);
	}

	SECTION("return at module scope is TS1108") {
		REQUIRE_THROWS_AS(test_utils::parse_source("return 1;"),
						  tscc::parse::return_outside_function_body);
	}

	SECTION("break outside a loop is TS1105") {
		REQUIRE_THROWS_AS(test_utils::parse_source("break;"),
						  tscc::parse::break_outside_iteration_or_switch);
	}

	SECTION("continue outside a loop is TS1104") {
		REQUIRE_THROWS_AS(test_utils::parse_source("continue;"),
						  tscc::parse::continue_outside_iteration);
	}

	SECTION("continue in a switch is still TS1104") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("switch (v) { default: continue; }"),
			tscc::parse::continue_outside_iteration);
	}

	SECTION("break in a switch is legal") {
		auto r = test_utils::parse_source("switch (v) { default: break; }");
		REQUIRE(r.root->children().size() == 1);
	}
}

#include <tscparse/ast/function_node.hpp>

TEST_CASE("function declarations", "[parser][function]") {
	SECTION("full declaration") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function add(a: number, b: number): number { return a + b; }");
		REQUIRE(node.name()->to_string() == "add");
		REQUIRE(node.parameters().size() == 2);
		REQUIRE(node.return_type() != nullptr);
		REQUIRE(node.body() != nullptr);
		REQUIRE(node.body()->statements().size() == 1);
	}

	SECTION("generic function") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function id<T>(x: T): T { return x; }");
		REQUIRE(node.type_parameters().size() == 1);
	}

	SECTION("generator") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function* gen() { }");
		REQUIRE(node.asterisk());
	}

	SECTION("defaulted parameter") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function f(a = 1) { }");
		REQUIRE(node.parameters()[0]->initializer() != nullptr);
	}

	SECTION("overload signature without body") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function f(a: string): void;");
		REQUIRE(node.body() == nullptr);
	}

	SECTION("nested return is legal, outer is not") {
		auto r = test_utils::parse_source(
			"function outer() { return inner(); }");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("arrow block body") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"f = (a) => { return a; };");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::assignment);
	}

	SECTION("bare-identifier arrow block body") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"g = x => { return x; };");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::assignment);
	}

	SECTION("function statement inside a block") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::block_statement_node>(
			"{ function local() { } local(); }");
		REQUIRE(node.statements().size() == 2);
	}
}

TEST_CASE("function expressions", "[parser][function]") {
	SECTION("anonymous function expression") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"f = function (a: number) { return a; };");
		auto& assign = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(
			stmt.expression());
		REQUIRE(assign.value().expression_kind() ==
				tscc::parse::ast::expression_node::kind::function_expr);
	}

	SECTION("named function expression called immediately") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"(function boot() { start(); })();");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
	}
}

#include <tscparse/ast/class_node.hpp>
#include <tscparse/ast/enum_node.hpp>
#include <tscparse/ast/export_default_node.hpp>

TEST_CASE("enum declarations", "[parser][enum]") {
	SECTION("auto-numbered members") {
		auto& node = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"enum Direction { Up, Down, Left, Right }");
		REQUIRE(node.name()->to_string() == "Direction");
		REQUIRE(node.members().size() == 4);
		REQUIRE(node.members()[0].initializer == nullptr);
		REQUIRE(!node.const_keyword());
	}

	SECTION("initializers and string members") {
		auto& node = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"enum Mixed { A = 1, B = A * 2, \"c-d\" = 3, }");
		REQUIRE(node.members().size() == 3);
		REQUIRE(node.members()[1].initializer != nullptr);
	}

	SECTION("const enum") {
		auto& node = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"const enum Flags { None = 0, All = 255 }");
		REQUIRE(node.const_keyword());
		REQUIRE(node.members().size() == 2);
	}

	SECTION("enum inside a block") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::block_statement_node>(
			"{ enum Local { A } }");
		REQUIRE(node.statements().size() == 1);
	}
}

TEST_CASE("declare forms", "[parser][declare]") {
	SECTION("declare var with annotation") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>(
			"declare var build: string;");
		REQUIRE(node.declare_keyword());
		REQUIRE(node.declarators()[0].type != nullptr);
	}

	SECTION("declare const") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>(
			"declare const version: number;");
		REQUIRE(node.declare_keyword());
	}

	SECTION("declare function without body") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"declare function greet(name: string): void;");
		REQUIRE(node.declare_keyword() != nullptr);
		REQUIRE(node.body() == nullptr);
	}

	SECTION("declare class") {
		auto& node = test_utils::parse_node<tscc::parse::ast::class_node>(
			"declare class Widget { render(): void; }");
		REQUIRE(node.declare_keyword() != nullptr);
	}

	SECTION("declare abstract class") {
		auto& node = test_utils::parse_node<tscc::parse::ast::class_node>(
			"declare abstract class Base { }");
		REQUIRE(node.abstract_keyword());
		REQUIRE(node.declare_keyword() != nullptr);
	}

	SECTION("declare enum and declare const enum") {
		auto& plain = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"declare enum E { A }");
		REQUIRE(plain.declare_keyword() != nullptr);
		auto& constant = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"declare const enum F { B }");
		REQUIRE(constant.const_keyword());
	}

	SECTION("var inside an ambient module is legal without declare") {
		auto r = test_utils::parse_source(
			"declare module \"m\" { var x: number; function f(): void; }");
		REQUIRE(r.root->children().size() == 1);
	}
}

TEST_CASE("export declarations", "[parser][export]") {
	SECTION("export function and class") {
		auto& fn = test_utils::parse_node<tscc::parse::ast::function_node>(
			"export function api(): void { }");
		REQUIRE(fn.export_keyword() != nullptr);
		auto& cls = test_utils::parse_node<tscc::parse::ast::class_node>(
			"export class Api { }");
		REQUIRE(cls.export_keyword() != nullptr);
	}

	SECTION("export const") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>(
			"export const limit = 10;");
		REQUIRE(node.export_keyword());
	}

	SECTION("export enum") {
		auto& node = test_utils::parse_node<tscc::parse::ast::enum_node>(
			"export enum Kind { A }");
		REQUIRE(node.export_keyword() != nullptr);
	}

	SECTION("export default expression") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::export_default_node>("export default make();");
		REQUIRE(node.expression() != nullptr);
		REQUIRE(node.declaration() == nullptr);
	}

	SECTION("export default anonymous function") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::export_default_node>(
			"export default function () { }");
		REQUIRE(node.declaration() != nullptr);
	}

	SECTION("export default anonymous class") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::export_default_node>(
			"export default class extends Base { }");
		REQUIRE(node.declaration() != nullptr);
	}

	SECTION("export as namespace") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::export_as_namespace_node>(
			"export as namespace MyLib;");
		REQUIRE(node.name()->to_string() == "MyLib");
	}
}

TEST_CASE("whole-file integration smoke", "[parser][integration]") {
	SECTION("a realistic module parses end to end") {
		auto r = test_utils::parse_source(R"ts(
import { EventEmitter } from "node:events";
import type { Logger } from "./logging";

export type Handler<T> = (event: T) => void | Promise<void>;

export interface Options {
	readonly name: string;
	retries?: number;
	tags: string[];
	on?: { [K in "start" | "stop"]?: Handler<K> };
}

export enum Level { Debug, Info = 10, Error = Level.Info * 10 }

const DEFAULTS: Options = { name: "svc", tags: [], retries: 3 };

export abstract class Service<T extends Options = Options> extends EventEmitter implements Disposable {
	static #count = 0;
	protected readonly config: T;
	#log?: Logger;

	constructor(config: T, private level: Level = Level.Info) {
		super();
		this.config = { ...DEFAULTS, ...config } as T;
		Service.#count++;
	}

	static get count(): number {
		return Service.#count;
	}

	abstract run(): Promise<void>;

	protected retry<R>(op: () => R, times = this.config.retries ?? 0): R {
		let lastError: unknown;
		for (let attempt = 0; attempt <= times; attempt++) {
			try {
				return op();
			} catch (error: unknown) {
				lastError = error;
				this.#log?.warn?.(`attempt ${attempt} failed`);
				continue;
			}
		}
		throw lastError;
	}

	[Symbol.dispose](): void {
		this.emit("stop");
	}
}

export function isError(value: unknown): value is Error {
	return value instanceof Error;
}

export default function boot(options?: Partial<Options>): void {
	const merged = { ...DEFAULTS, ...options };
	let attempts = 0;
	do {
		attempts++;
	} while (attempts < (merged.retries ?? 1));

	switch (merged.name) {
		case "svc":
			break;
		default: {
			const names: Array<Array<string>> = [];
			for (const tag of merged.tags) names.push([tag]);
			outer: for (let i = 0; i < names.length; i++) {
				if (!names[i]) continue outer;
			}
		}
	}
}
)ts");
		REQUIRE(r.root != nullptr);
		REQUIRE(r.root->children().size() == 9);
	}
}

TEST_CASE("async, yield, and using", "[parser][async]") {
	SECTION("async function declaration") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"async function load(): Promise<void> { await work(); }");
		REQUIRE(node.async_keyword());
		REQUIRE(node.body() != nullptr);
	}

	SECTION("export async function") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"export async function api() { }");
		REQUIRE(node.async_keyword());
		REQUIRE(node.export_keyword() != nullptr);
	}

	SECTION("async arrows") {
		auto& one = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"f = async x => await go(x);");
		auto& assign1 = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(
			one.expression());
		auto& arrow1 = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(
			assign1.value());
		REQUIRE(arrow1.async_keyword());

		auto& two = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"g = async (a, b) => { return a + b; };");
		auto& assign2 = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(
			two.expression());
		auto& arrow2 = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(
			assign2.value());
		REQUIRE(arrow2.async_keyword());
		REQUIRE(arrow2.parameters().size() == 2);
	}

	SECTION("async arrow with a rest parameter") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"h = async (...args) => args;");
		auto& assign = static_cast<
			const tscc::parse::ast::assignment_expression_node&>(
			stmt.expression());
		auto& arrow = static_cast<
			const tscc::parse::ast::arrow_function_expression_node&>(
			assign.value());
		REQUIRE(arrow.parameters().size() == 1);
		REQUIRE(arrow.parameters()[0]->is_rest());
	}

	SECTION("async as a plain identifier") {
		auto& call = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("async(5);");
		REQUIRE(call.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);

		auto& access = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("async.then();");
		REQUIRE(access.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);

		auto& decl = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>("let async = 1;");
		REQUIRE(decl.declarators()[0].name->to_string() == "async");
	}

	SECTION("async function expression") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>(
			"run(async function () { await it(); });");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
	}

	SECTION("async class methods still work") {
		auto& node = test_utils::parse_node<tscc::parse::ast::class_node>(
			"class S { async run() { await this.step(); } }");
		REQUIRE(node.members()[0]->modifiers().size() == 1);
	}

	SECTION("yield forms") {
		auto r = test_utils::parse_source(
			"function* gen() { yield; yield 1; yield* inner(); "
			"const x = yield ask(); }");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("bare yield before a line break") {
		auto r = test_utils::parse_source(
			"function* gen() { yield\nnext(); }");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("for await of") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::for_statement_node>(
			"for await (const chunk of stream) use(chunk);");
		REQUIRE(node.await_keyword());
		REQUIRE(node.statement_kind() ==
				statement_node::kind::for_of_statement);
	}

	SECTION("using declarations") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>(
			"using handle = open();");
		REQUIRE(node.keyword()->to_string() == "using");
		REQUIRE(node.declarators()[0].initializer != nullptr);
	}

	SECTION("await using declarations") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::variable_statement_node>(
			"await using conn = connect();");
		REQUIRE(node.await_keyword());
	}

	SECTION("using as a plain identifier") {
		auto& stmt = test_utils::parse_node<
			tscc::parse::ast::expression_statement_node>("using(5);");
		REQUIRE(stmt.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::call);
	}

	SECTION("await expressions still parse") {
		auto r = test_utils::parse_source("await ready();");
		REQUIRE(r.root->children().size() == 1);
	}

	SECTION("declare async is TS1040") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare async function f(): void;"),
			tscc::parse::async_modifier_in_ambient_context);
	}

	SECTION("export default async arrow") {
		auto& node = test_utils::parse_node<
			tscc::parse::ast::export_default_node>(
			"export default async () => { await boot(); };");
		REQUIRE(node.expression() != nullptr);
	}
}

#include <tscparse/ast/binding_pattern.hpp>
#include <tscparse/error/destructuring_pattern_expected.hpp>
#include <tscparse/error/identifier_expected.hpp>

namespace {

const tscc::parse::ast::binding_pattern& first_pattern(
	const tscc::parse::ast::variable_statement_node& node) {
	REQUIRE(node.declarators().size() >= 1);
	REQUIRE(node.declarators()[0].pattern != nullptr);
	REQUIRE_FALSE(node.declarators()[0].name);
	return *node.declarators()[0].pattern;
}

}  // namespace

TEST_CASE("destructuring declarations", "[parser][statement][destructuring]") {
	using tscc::parse::ast::binding_pattern;

	SECTION("object shorthand, default, rename, and rest") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const {a, b = 1, c: d, ...rest} = x;");
		auto& pattern = first_pattern(node);
		REQUIRE(pattern.pattern_kind() == binding_pattern::kind::object);
		REQUIRE(pattern.elements().size() == 4);

		auto& shorthand = pattern.elements()[0];
		REQUIRE_FALSE(shorthand.name.has_value());
		REQUIRE(shorthand.target->is_identifier());
		REQUIRE(shorthand.target->identifier()->to_string() == "a");
		REQUIRE(shorthand.initializer == nullptr);

		auto& defaulted = pattern.elements()[1];
		REQUIRE(defaulted.target->identifier()->to_string() == "b");
		REQUIRE(defaulted.eq);
		REQUIRE(defaulted.initializer != nullptr);

		auto& renamed = pattern.elements()[2];
		REQUIRE(renamed.name.has_value());
		REQUIRE_FALSE(renamed.name->is_computed());
		REQUIRE(renamed.name->token()->to_string() == "c");
		REQUIRE(renamed.colon);
		REQUIRE(renamed.target->identifier()->to_string() == "d");

		auto& rest = pattern.elements()[3];
		REQUIRE(rest.ellipsis);
		REQUIRE(rest.target->identifier()->to_string() == "rest");

		REQUIRE(node.declarators()[0].initializer != nullptr);
	}

	SECTION("string, numeric, and computed property names") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const {\"s\": a, 0: b, [key]: c} = x;");
		auto& pattern = first_pattern(node);
		REQUIRE(pattern.elements().size() == 3);
		REQUIRE(pattern.elements()[0].name.has_value());
		REQUIRE(pattern.elements()[1].name.has_value());
		auto& computed = pattern.elements()[2];
		REQUIRE(computed.name->is_computed());
		REQUIRE(computed.name->computed()->expression().parent() != nullptr);
		REQUIRE(computed.target->identifier()->to_string() == "c");
	}

	SECTION("nested patterns as renamed targets") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const {a: {b}, c: [d]} = x;");
		auto& pattern = first_pattern(node);
		REQUIRE(pattern.elements().size() == 2);
		auto& object_target = pattern.elements()[0];
		REQUIRE_FALSE(object_target.target->is_identifier());
		REQUIRE(object_target.target->pattern()->pattern_kind() ==
				binding_pattern::kind::object);
		REQUIRE(object_target.target->pattern()->elements().size() == 1);
		auto& array_target = pattern.elements()[1];
		REQUIRE(array_target.target->pattern()->pattern_kind() ==
				binding_pattern::kind::array);
	}

	SECTION("array pattern with holes, defaults, nesting, and rest") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const [a, , b = 2, [c], {d}, ...rest] = x;");
		auto& pattern = first_pattern(node);
		REQUIRE(pattern.pattern_kind() == binding_pattern::kind::array);
		REQUIRE(pattern.elements().size() == 6);
		REQUIRE(pattern.elements()[0].target->is_identifier());
		REQUIRE_FALSE(pattern.elements()[1].target.has_value());
		REQUIRE(pattern.elements()[2].initializer != nullptr);
		REQUIRE_FALSE(pattern.elements()[3].target->is_identifier());
		REQUIRE_FALSE(pattern.elements()[4].target->is_identifier());
		REQUIRE(pattern.elements()[5].ellipsis);
	}

	SECTION("array rest may bind a nested pattern") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const [...[a, b]] = x;");
		auto& pattern = first_pattern(node);
		REQUIRE(pattern.elements().size() == 1);
		REQUIRE(pattern.elements()[0].ellipsis);
		REQUIRE_FALSE(pattern.elements()[0].target->is_identifier());
	}

	SECTION("pattern declarator with type annotation") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"const [a, b]: [number, string] = pair;");
		auto& decl = node.declarators()[0];
		REQUIRE(decl.pattern != nullptr);
		REQUIRE(decl.type != nullptr);
		REQUIRE(decl.initializer != nullptr);
	}

	SECTION("patterns in for-of heads") {
		auto& node = parse_statement<tscc::parse::ast::for_statement_node>(
			"for (const [k, v] of pairs) { }");
		auto* init = dynamic_cast<const tscc::parse::ast::
			variable_statement_node*>(node.initializer());
		REQUIRE(init != nullptr);
		REQUIRE(init->declarators()[0].pattern != nullptr);
	}

	SECTION("empty comma slot in an object pattern is TS1180") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const {,} = x;"),
			tscc::parse::property_destructuring_pattern_expected);
	}

	SECTION("bad array element is TS1181") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const [;] = x;"),
			tscc::parse::array_element_destructuring_pattern_expected);
	}

	SECTION("rest default is TS1186") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const [...r = []] = x;"),
			tscc::parse::rest_element_cannot_have_initializer);
	}

	SECTION("trailing comma after rest is TS1013") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("const {...r,} = x;"),
			tscc::parse::rest_may_not_have_trailing_comma);
	}

	SECTION("element after rest is TS2462") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const {...r, b} = x;"),
						  tscc::parse::rest_element_must_be_last);
		REQUIRE_THROWS_AS(test_utils::parse_source("const [...a, b] = x;"),
						  tscc::parse::rest_element_must_be_last);
	}

	SECTION("object rest target must be an identifier") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const {...{a}} = x;"),
						  tscc::parse::identifier_expected);
	}

	SECTION("non-identifier shorthand is TS1005") {
		REQUIRE_THROWS_AS(test_utils::parse_source("const {\"s\"} = x;"),
						  tscc::parse::expected_token);
		REQUIRE_THROWS_AS(test_utils::parse_source("const {[k]} = x;"),
						  tscc::parse::expected_token);
	}

	SECTION("using declarations may not have binding patterns") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("using {a} = x;"),
			tscc::parse::using_declarations_may_not_have_binding_patterns);
	}

	SECTION("using followed by a bracket is an element access") {
		auto& node =
			parse_statement<tscc::parse::ast::expression_statement_node>(
				"using [a] = x;");
		REQUIRE(node.expression().expression_kind() ==
				tscc::parse::ast::expression_node::kind::assignment);
	}

	SECTION("destructuring catch binding") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { } catch ({message, stack}) { }");
		REQUIRE(node.catch_pattern() != nullptr);
		REQUIRE_FALSE(node.catch_binding());
		REQUIRE(node.catch_pattern()->elements().size() == 2);
	}

	SECTION("destructuring catch binding with annotation") {
		auto& node = parse_statement<tscc::parse::ast::try_statement_node>(
			"try { } catch ({message}: any) { }");
		REQUIRE(node.catch_pattern() != nullptr);
		REQUIRE(node.catch_type() != nullptr);
	}

	SECTION("destructuring parameters") {
		auto& node = test_utils::parse_node<tscc::parse::ast::function_node>(
			"function f({a, b: {c}}: T, [d] = [], ...[e]: any[]) { }");
		REQUIRE(node.parameters().size() == 3);
		REQUIRE(node.parameters()[0]->pattern() != nullptr);
		REQUIRE(node.parameters()[0]->type() != nullptr);
		REQUIRE(node.parameters()[1]->pattern() != nullptr);
		REQUIRE(node.parameters()[1]->initializer() != nullptr);
		REQUIRE(node.parameters()[2]->is_rest());
		REQUIRE(node.parameters()[2]->pattern() != nullptr);
	}
}

#include <tscparse/ast/global_augmentation_node.hpp>
#include <tscparse/error/ambient_context_errors.hpp>
#include <tscparse/error/duplicate_default_export.hpp>
#include <tscparse/error/parameter_initializer_errors.hpp>
#include <tscparse/error/statement_placement_errors.hpp>

TEST_CASE("grammar gates", "[parser][statement][gates]") {
	SECTION("with statements are TS1101") {
		REQUIRE_THROWS_AS(test_utils::parse_source("with (window) { }"),
						  tscc::parse::with_statements_not_allowed);
	}

	SECTION("lexical declarations as lone bodies are TS1156") {
		REQUIRE_THROWS_AS(test_utils::parse_source("if (x) let y = 1;"),
						  tscc::parse::declaration_only_inside_block);
		REQUIRE_THROWS_AS(test_utils::parse_source("while (x) const z = 1;"),
						  tscc::parse::declaration_only_inside_block);
		REQUIRE_THROWS_AS(test_utils::parse_source("if (x) using u = x;"),
						  tscc::parse::declaration_only_inside_block);
	}

	SECTION("var and blocks stay legal as lone bodies") {
		REQUIRE_NOTHROW(test_utils::parse_source("if (x) var y = 1;"));
		REQUIRE_NOTHROW(test_utils::parse_source("if (x) { let y = 1; }"));
		REQUIRE_NOTHROW(
			test_utils::parse_source("if (x) for (const i of xs) use(i);"));
	}

	SECTION("ambient initializers are TS1039") {
		REQUIRE_THROWS_AS(test_utils::parse_source("declare var x = 1;"),
						  tscc::parse::initializers_not_allowed_in_ambient);
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare namespace N { var v = 3; }"),
			tscc::parse::initializers_not_allowed_in_ambient);
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare class C { x = 1; }"),
			tscc::parse::initializers_not_allowed_in_ambient);
	}

	SECTION("ambient implementations are TS1183") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare function f(): void { }"),
			tscc::parse::implementation_in_ambient_context);
		REQUIRE_THROWS_AS(
			test_utils::parse_source(
				"declare namespace N { function g(): void { } }"),
			tscc::parse::implementation_in_ambient_context);
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare class C { m(): void { } }"),
			tscc::parse::implementation_in_ambient_context);
	}

	SECTION("ambient signatures stay legal") {
		REQUIRE_NOTHROW(test_utils::parse_source(
			"declare function f(): void;\n"
			"declare class C { m(): void; get a(): number; }\n"
			"declare var x: number;"));
	}

	SECTION("duplicate default exports are TS2528") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("export default 1;\nexport default 2;"),
			tscc::parse::duplicate_default_export);
	}

	SECTION("signature parameter initializers are TS2371") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("type F = (a: number = 1) => void;"),
			tscc::parse::parameter_initializer_only_in_implementation);
	}

	SECTION("question mark with initializer is TS1015") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("function f(a?: number = 1) { }"),
			tscc::parse::parameter_question_mark_and_initializer);
	}

	SECTION("declare global") {
		auto& node =
			test_utils::parse_node<tscc::parse::ast::global_augmentation_node>(
				"declare global { interface Window { tscc: boolean; } }");
		REQUIRE(node.global_keyword()->to_string() == "global");
		REQUIRE(node.children().size() == 1);
	}

	SECTION("declare global bodies are ambient") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("declare global { var v = 1; }"),
			tscc::parse::initializers_not_allowed_in_ambient);
	}

	SECTION("dynamic import statements") {
		REQUIRE_NOTHROW(test_utils::parse_source("import(\"m\");"));
		REQUIRE_NOTHROW(test_utils::parse_source("import.meta.url;"));
		REQUIRE_NOTHROW(
			test_utils::parse_source("if (x) { import(\"m\").then(go); }"));
	}
}

TEST_CASE("whole-file integration: phase-2 features",
		  "[parser][integration]") {
	static const char source[] = R"ts(
import config from "./config.json" with { type: "json" };

declare global {
  interface Window { tscc: boolean; }
}

declare namespace Legacy {
  const version: string;
  function boot(flags: string[]): void;
  class Runner { run(): Promise<number>; }
}

type Handler = ({ id, payload }: { id: number; payload: string },
                ...rest: unknown[]) => void;

const pick = <T,>(xs: T[]) => xs[0];
const first = pick<number>([1, 2, 3]);
const asserted = <string>JSON.parse("\"x\"");
const bound = pick<string>;

@sealed
export default class Service {
  @observable state = { ready: false };
  #token = "";

  constructor(@inject readonly transport: Transport,
              { retries = 3, timeouts: [connect, read] = [1, 2] }:
                  Options = {}) {
    if (new.target) { this.#token = `${connect}:${read}:${retries}`; }
  }

  @log static async load({ url }: { url: string }): Promise<Service> {
    const mod = await import(url);
    return new Service(mod.default, {});
  }

  has(candidate: unknown) { return #token in (candidate as Service); }
}

export function drain([head = null, ...tail]: (string | null)[],
                      { onEach }: { onEach?: Handler } = {}) {
  try {
    for (const [index, item] of tail.entries()) {
      if (item == null) continue;
      onEach?.({ id: index, payload: item });
    }
  } catch ({ message, stack }) {
    console.error(message ?? stack);
  } finally {
    void head;
  }
}
)ts";
	auto r = test_utils::parse_source(source);
	// import, declare global, declare namespace, type, 4 consts,
	// default class, function.
	REQUIRE(r.root->children().size() == 10);
}

TEST_CASE("await using disambiguation, Microsoft-equivalent",
		  "[parser][statement]") {
	SECTION("await using declarations still parse") {
		auto& node = parse_statement<tscc::parse::ast::variable_statement_node>(
			"await using res = open();");
		REQUIRE(node.await_keyword());
		REQUIRE(node.declarators()[0].name->to_string() == "res");
	}

	SECTION("await using [ is an element access expression") {
		REQUIRE_NOTHROW(test_utils::parse_source("await using [0];"));
	}

	SECTION("await using with an object pattern is TS1492") {
		REQUIRE_THROWS_AS(
			test_utils::parse_source("await using {a} = x;"),
			tscc::parse::using_declarations_may_not_have_binding_patterns);
	}
}
