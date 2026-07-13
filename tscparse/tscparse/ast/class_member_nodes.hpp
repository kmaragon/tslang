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

#include <memory>
#include <vector>
#include <tsclex/token.hpp>
#include "ast_node.hpp"
#include "expression/expression_node.hpp"
#include "parameter_node.hpp"
#include "decorator.hpp"
#include "property_name.hpp"
#include "statement/block_statement_node.hpp"
#include "type/index_signature_node.hpp"
#include "type/type_definition.hpp"
#include "type/type_parameter_node.hpp"

namespace tscc::parse::state {
class class_body_state;
class class_member_state;
class class_property_state;
class class_method_state;
class class_accessor_state;
class class_method_tail_state;
class class_accessor_tail_state;
class object_literal_state;
}  // namespace tscc::parse::state

namespace tscc::parse::ast {

/**
 * \brief Abstract base class for class body members
 *
 * Modifiers are kept as the raw token list in source order
 * (`public`, `private`, `protected`, `static`, `readonly`,
 * `abstract`, `override`, `declare`, `accessor`, `async`);
 * combination legality is a later-pass concern.
 */
class class_member_node : public ast_node {
public:
	/**
	 * \brief Discriminant for class member dispatch
	 */
	enum class kind : uint8_t {
		property,
		method,
		constructor_kind,
		accessor,
		index_signature_member,
		static_block,
		// Auto-accessors (`accessor x = 1`) deliberately parse as
		// properties carrying the `accessor` modifier, mirroring how
		// Microsoft models them on PropertyDeclaration.
	};

	~class_member_node() override = default;

	ast_node::kind node_kind() const noexcept final {
		return ast_node::kind::class_member;
	}

	/**
	 * \brief Get the class member kind
	 */
	[[nodiscard]] virtual class_member_node::kind member_kind()
		const noexcept = 0;

	/**
	 * \brief Get the decorators in source order
	 */
	[[nodiscard]] const std::vector<decorator>& decorators() const noexcept {
		return decorators_;
	}

	/**
	 * \brief Get the modifier tokens in source order
	 */
	[[nodiscard]] const std::vector<lex::token>& modifiers() const noexcept {
		return modifiers_;
	}

protected:
	class_member_node() = default;

	friend class state::class_body_state;
	friend class state::class_member_state;
	friend class state::object_literal_state;

	std::vector<decorator> decorators_;
	std::vector<lex::token> modifiers_;
};

/**
 * \brief AST node for class properties (`readonly x?: T = init;`)
 */
class class_property_node final : public class_member_node {
public:
	class_property_node() = default;

	class_member_node::kind member_kind() const noexcept override {
		return kind::property;
	}

	/**
	 * \brief Get the property name
	 */
	[[nodiscard]] const property_name& name() const noexcept { return *name_; }

	/**
	 * \brief Get the optional `?` token
	 */
	[[nodiscard]] const lex::token& question() const noexcept {
		return question_;
	}

	/**
	 * \brief Get the definite-assignment `!` token
	 */
	[[nodiscard]] const lex::token& exclamation() const noexcept {
		return exclamation_;
	}

	/**
	 * \brief Get the type annotation, or nullptr
	 */
	[[nodiscard]] const type_definition* type() const noexcept {
		return type_.get();
	}

	/**
	 * \brief Get the initializer, or nullptr
	 */
	[[nodiscard]] const expression_node* initializer() const noexcept {
		return initializer_.get();
	}

private:
	friend class state::class_member_state;
	friend class state::class_property_state;

	std::optional<property_name> name_;
	lex::token question_;
	lex::token exclamation_;
	lex::token colon_;
	std::unique_ptr<const type_definition> type_;
	lex::token eq_;
	std::unique_ptr<const expression_node> initializer_;
	lex::token semicolon_;
};

/**
 * \brief AST node for class methods and constructors
 *
 * member_kind() distinguishes them; a constructor stores its keyword
 * as the (simple) name. A method without a body is an overload
 * signature.
 */
class class_method_node final : public class_member_node {
public:
	explicit class_method_node(bool is_constructor);

	class_member_node::kind member_kind() const noexcept override {
		return is_constructor_ ? kind::constructor_kind : kind::method;
	}

	/**
	 * \brief Get the generator `*` token, if written
	 */
	[[nodiscard]] const lex::token& asterisk() const noexcept {
		return asterisk_;
	}

	/**
	 * \brief Get the method name
	 */
	[[nodiscard]] const property_name& name() const noexcept { return *name_; }

	/**
	 * \brief Get the optional `?` token
	 */
	[[nodiscard]] const lex::token& question() const noexcept {
		return question_;
	}

	/**
	 * \brief Get the type parameters
	 */
	[[nodiscard]] const std::vector<
		std::unique_ptr<const type_parameter_node>>&
	type_parameters() const noexcept {
		return type_parameters_;
	}

	/**
	 * \brief Get the parameters
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept {
		return parameters_;
	}

	/**
	 * \brief Get the return type annotation, or nullptr
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept {
		return return_type_.get();
	}

	/**
	 * \brief Get the body; nullptr for overload signatures
	 */
	[[nodiscard]] const block_statement_node* body() const noexcept {
		return body_.get();
	}

private:
	friend class state::class_member_state;
	friend class state::class_method_state;
	friend class state::class_method_tail_state;
	friend class state::object_literal_state;

	bool is_constructor_;
	lex::token asterisk_;
	std::optional<property_name> name_;
	lex::token question_;
	lex::token less_than_;
	std::vector<std::unique_ptr<const type_parameter_node>> type_parameters_;
	lex::token greater_than_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
	std::unique_ptr<const block_statement_node> body_;
	lex::token semicolon_;
};

/**
 * \brief AST node for class accessors (`get x(): T { }`, `set x(v) { }`)
 */
class class_accessor_node final : public class_member_node {
public:
	explicit class_accessor_node(lex::token accessor_keyword);

	class_member_node::kind member_kind() const noexcept override {
		return kind::accessor;
	}

	/**
	 * \brief Get the `get`/`set` keyword
	 */
	[[nodiscard]] const lex::token& accessor_keyword() const noexcept {
		return accessor_;
	}

	/**
	 * \brief Get the accessor name
	 */
	[[nodiscard]] const property_name& name() const noexcept { return *name_; }

	/**
	 * \brief Get the parameters (empty for getters, one for setters)
	 */
	[[nodiscard]] const std::vector<std::unique_ptr<const parameter_node>>&
	parameters() const noexcept {
		return parameters_;
	}

	/**
	 * \brief Get the return type annotation, or nullptr
	 */
	[[nodiscard]] const type_definition* return_type() const noexcept {
		return return_type_.get();
	}

	/**
	 * \brief Get the body; nullptr in ambient/abstract contexts
	 */
	[[nodiscard]] const block_statement_node* body() const noexcept {
		return body_.get();
	}

private:
	friend class state::class_member_state;
	friend class state::class_accessor_state;
	friend class state::class_accessor_tail_state;
	friend class state::object_literal_state;

	lex::token accessor_;
	std::optional<property_name> name_;
	lex::token open_paren_;
	std::vector<std::unique_ptr<const parameter_node>> parameters_;
	lex::token close_paren_;
	lex::token colon_;
	std::unique_ptr<const type_definition> return_type_;
	std::unique_ptr<const block_statement_node> body_;
	lex::token semicolon_;
};

/**
 * \brief AST node wrapping an index signature class member
 */
class class_index_signature_node final : public class_member_node {
public:
	explicit class_index_signature_node(
		std::unique_ptr<const index_signature_node> signature);

	class_member_node::kind member_kind() const noexcept override {
		return kind::index_signature_member;
	}

	/**
	 * \brief Get the wrapped index signature
	 */
	[[nodiscard]] const index_signature_node& signature() const noexcept {
		return *signature_;
	}

private:
	std::unique_ptr<const index_signature_node> signature_;
};

/**
 * \brief AST node for static initialization blocks (`static { ... }`)
 */
class class_static_block_node final : public class_member_node {
public:
	class_static_block_node(lex::token static_keyword,
							std::unique_ptr<const block_statement_node> body);

	class_member_node::kind member_kind() const noexcept override {
		return kind::static_block;
	}

	/**
	 * \brief Get the block body
	 */
	[[nodiscard]] const block_statement_node& body() const noexcept {
		return *body_;
	}

private:
	lex::token static_;
	std::unique_ptr<const block_statement_node> body_;
};

}  // namespace tscc::parse::ast
