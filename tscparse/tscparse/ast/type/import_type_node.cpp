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

#include "import_type_node.hpp"

using namespace tscc::parse::ast;

import_type_node::import_type_node(lex::token typeof_keyword,
								   lex::token import_keyword)
	: typeof_keyword_(std::move(typeof_keyword)),
	  import_keyword_(std::move(import_keyword)) {}

bool import_type_node::is_type_of() const noexcept {
	return static_cast<bool>(typeof_keyword_);
}

const tscc::lex::token* import_type_node::typeof_keyword() const noexcept {
	return typeof_keyword_ ? &typeof_keyword_ : nullptr;
}

const tscc::lex::token& import_type_node::import_keyword() const noexcept {
	return import_keyword_;
}

lexeme<std::string> import_type_node::specifier() const {
	return {&specifier_};
}

const tscc::lex::token* import_type_node::attributes_keyword() const noexcept {
	return attributes_keyword_ ? &attributes_keyword_ : nullptr;
}

const std::vector<import_attribute>& import_type_node::attributes()
	const noexcept {
	return attributes_;
}

const qualified_name& import_type_node::qualifier() const noexcept {
	return qualifier_;
}

const std::vector<std::unique_ptr<const type_definition>>&
import_type_node::type_arguments() const noexcept {
	return type_arguments_;
}
