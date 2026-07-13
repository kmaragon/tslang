/*
 * TSCC - a Typescript Compiler
 * Copyright (c) 2025-2026. Keef Aragon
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

// The single authoritative list of token types. Everything about the
// token container derives from it: the token_kind enum, the type->kind
// traits, the storage size/alignment, and the visit/copy/move/destroy/
// equality dispatch switches in token.hpp / token.cpp.
//
// To add a token type:
//   1. create tokens/<name>_token.{hpp,cpp} (class deriving from
//      tokens::basic_token, with operator== / operator!= / to_string),
//   2. #include the header in token.hpp (alphabetical order),
//   3. add one X(<name>_token) line below (alphabetical order).
// Nothing else — the dispatch machinery regenerates from this list, and
// a missing visit case would fail to compile (-Wswitch covers the enum).
//
// The list is intentionally NOT a std::variant: with ~160 alternatives
// the variant type appears in every related mangled symbol (~4KB per
// name, tens of thousands of weak symbols per translation unit), which
// once broke static-library builds outright. See token.hpp.

// clang-format off
#define TSCC_FOR_EACH_TOKEN(X) \
	X(abstract_token) \
	X(accessor_token) \
	X(ampersand_eq_token) \
	X(ampersand_token) \
	X(any_token) \
	X(as_token) \
	X(assert_token) \
	X(asserts_token) \
	X(asterisk_eq_token) \
	X(asterisk_token) \
	X(async_token) \
	X(at_token) \
	X(await_token) \
	X(bar_eq_token) \
	X(bar_token) \
	X(bigint_token) \
	X(boolean_token) \
	X(break_token) \
	X(caret_eq_token) \
	X(caret_token) \
	X(case_token) \
	X(catch_token) \
	X(class_token) \
	X(close_brace_token) \
	X(close_bracket_token) \
	X(close_paren_token) \
	X(colon_token) \
	X(comma_token) \
	X(comment_token) \
	X(conflict_marker_trivia_token) \
	X(const_token) \
	X(constant_value_token) \
	X(constructor_token) \
	X(continue_token) \
	X(debugger_token) \
	X(declare_token) \
	X(default_token) \
	X(delete_token) \
	X(do_token) \
	X(dot_token) \
	X(double_ampersand_eq_token) \
	X(double_ampersand_token) \
	X(double_asterisk_eq_token) \
	X(double_asterisk_token) \
	X(double_bar_eq_token) \
	X(double_bar_token) \
	X(double_eq_token) \
	X(double_greater_eq_token) \
	X(double_greater_token) \
	X(double_less_eq_token) \
	X(double_less_token) \
	X(double_minus_token) \
	X(double_plus_token) \
	X(double_question_eq_token) \
	X(double_question_token) \
	X(else_token) \
	X(enum_token) \
	X(eq_greater_token) \
	X(eq_token) \
	X(exclamation_eq_eq_token) \
	X(exclamation_eq_token) \
	X(exclamation_token) \
	X(export_token) \
	X(extends_token) \
	X(false_token) \
	X(finally_token) \
	X(for_token) \
	X(from_token) \
	X(function_token) \
	X(get_token) \
	X(global_token) \
	X(greater_eq_token) \
	X(greater_token) \
	X(identifier_token) \
	X(if_token) \
	X(implements_token) \
	X(import_token) \
	X(in_token) \
	X(infer_token) \
	X(instanceof_token) \
	X(interface_token) \
	X(interpolated_string_chunk_token) \
	X(interpolated_string_end_token) \
	X(interpolated_string_start_token) \
	X(intrinsic_token) \
	X(is_token) \
	X(jsdoc_token) \
	X(jsx_attribute_name_token) \
	X(jsx_attribute_value_end_token) \
	X(jsx_attribute_value_start_token) \
	X(jsx_attribute_value_token) \
	X(jsx_element_close_token) \
	X(jsx_element_end_token) \
	X(jsx_element_start_token) \
	X(jsx_self_closing_token) \
	X(jsx_text_token) \
	X(keyof_token) \
	X(less_eq_token) \
	X(less_token) \
	X(let_token) \
	X(minus_eq_token) \
	X(minus_token) \
	X(module_token) \
	X(multiline_comment_token) \
	X(namespace_token) \
	X(never_token) \
	X(new_token) \
	X(newline_token) \
	X(null_token) \
	X(number_token) \
	X(object_token) \
	X(of_token) \
	X(open_brace_token) \
	X(open_bracket_token) \
	X(open_paren_token) \
	X(out_token) \
	X(override_token) \
	X(package_token) \
	X(percent_eq_token) \
	X(percent_token) \
	X(plus_eq_token) \
	X(plus_token) \
	X(private_token) \
	X(protected_token) \
	X(public_token) \
	X(question_dot_token) \
	X(question_token) \
	X(readonly_token) \
	X(regex_token) \
	X(require_token) \
	X(return_token) \
	X(satisfies_token) \
	X(semicolon_token) \
	X(set_token) \
	X(shebang_token) \
	X(slash_eq_token) \
	X(slash_token) \
	X(static_token) \
	X(string_token) \
	X(super_token) \
	X(switch_token) \
	X(symbol_token) \
	X(template_end_token) \
	X(template_start_token) \
	X(this_token) \
	X(throw_token) \
	X(tilde_token) \
	X(triple_dot_token) \
	X(triple_eq_token) \
	X(triple_greater_eq_token) \
	X(triple_greater_token) \
	X(true_token) \
	X(try_token) \
	X(type_token) \
	X(typeof_token) \
	X(undefined_token) \
	X(unique_token) \
	X(unknown_token) \
	X(using_token) \
	X(var_token) \
	X(void_token) \
	X(while_token) \
	X(with_token) \
	X(yield_token)
// clang-format on
