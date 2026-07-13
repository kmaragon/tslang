/*
 * TSCC - a Typescript Compiler
 * Copyright (c) 2025. Keef Aragon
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

#include <exception>
#include <memory>
#include <optional>
#include <tsclex/lexer.hpp>
#include <tsclex/token.hpp>
#include <vector>
#include "ast/ast_node.hpp"
#include "ast/source_file_node.hpp"
#include "ast/type/type_definition.hpp"
#include "parser_observer.hpp"
#include "state/parser_state.hpp"
#include "state/state_result.hpp"
#include "trivia_index.hpp"

namespace tscc::parse {

/**
 * \brief Parser that eagerly produces a complete AST from a token stream
 *
 * Consumes all tokens from the lexer and returns a source_file_node
 * containing all top-level declarations.
 */
class parser {
public:
	/**
	 * \brief Set a global observer for parser state transitions
	 *
	 * The observer receives on_push() calls whenever any parser instance
	 * pushes a new state. Set to nullptr to disable observation.
	 * Not thread-safe — set once before parsing begins.
	 */
	static void set_observer(parser_observer* obs) noexcept;

	/**
	 * \brief Construct a parser
	 *
	 * \param lexer The lexer to consume tokens from
	 * \param trivia_idx Optional trivia index to populate during parsing (can
	 * be nullptr)
	 */
	parser(lex::lexer& lexer, trivia_index* trivia_idx = nullptr);

	// Disable copy / move
	parser(const parser&) = delete;
	parser(parser&&) = delete;

	/**
	 * \brief Parse the entire source file and return the root AST node
	 */
	std::unique_ptr<ast::source_file_node> parse();

	/**
	 * \brief Whether a line break occurred before the token being processed
	 *
	 * True when at least one newline token was consumed since the last
	 * non-newline token. States use this for grammar rules that are
	 * line-break sensitive (e.g. no line break is permitted before the
	 * `extends` of a conditional type).
	 */
	[[nodiscard]] bool newline_before_current() const noexcept;

	/**
	 * \brief A re-bound `extends` clause handed off by an infer constraint
	 *
	 * When `infer U extends V` is followed by `?` in a context where
	 * conditional types are allowed, Microsoft rewinds the constraint
	 * tryParse so that `extends V` re-binds as the extends clause of the
	 * enclosing conditional. Both readings consume identical tokens, so
	 * this parser performs the re-bind structurally instead of rewinding:
	 * infer_type_state deposits the clause here and completes bare, and
	 * the enclosing type_expression_state collects it while the `?` that
	 * triggered the re-bind travels up the completion chain.
	 */
	struct rebound_extends_clause {
		lex::token keyword;
		std::unique_ptr<const ast::type_definition> type;
	};

	/**
	 * \brief Deposit a re-bound extends clause (see rebound_extends_clause)
	 */
	void set_rebound_extends_clause(rebound_extends_clause clause) noexcept;

	/**
	 * \brief Take the pending re-bound extends clause, if any
	 */
	[[nodiscard]] std::optional<rebound_extends_clause>
	take_rebound_extends_clause() noexcept;

	/**
	 * \brief Replace the current token with a synthesized remainder
	 *
	 * Used to split compound punctuation the lexer scanned greedily when
	 * the grammar consumes only its first character — `>>` closing two
	 * nested type argument lists, `>=` closing a list before a default.
	 * The state consuming the first character installs the remainder
	 * (located one column further) and completes with reprocess; the
	 * substituted token becomes the current token until it is consumed,
	 * which also advances past the original compound token.
	 */
	void substitute_current(lex::token replacement) noexcept;

	/**
	 * \brief Queue a token to be seen before the current one
	 *
	 * Used by two-token dispatch states to hand a consumed token back
	 * to the stream when the lookahead resolves the other way (`async`
	 * that turned out not to modify anything, `await` that was not
	 * `await using`). Combine with a reprocess result so the injected
	 * token becomes current immediately.
	 */
	void inject_token(lex::token token);

	/**
	 * \brief Begin recording consumed tokens for a speculative parse
	 *
	 * From this point every consumed token is buffered. If a parse
	 * error is thrown while speculating (or the initiating state calls
	 * abort_speculation()), the parser pops every state pushed since,
	 * re-queues the buffered tokens, and sets the speculation-failed
	 * flag; the initiating state then re-sees its first token and must
	 * take the non-speculative reading. Call from process() *before*
	 * returning the push that starts the speculative child, so the
	 * triggering token itself is recorded.
	 *
	 * Speculation nests: an inner speculative parse inside an outer one
	 * records into both frames, and an inner rollback truncates the
	 * outer frame so the replayed tokens are not double-recorded.
	 */
	void begin_speculation();

	/**
	 * \brief Accept the speculative parse; the buffer is discarded
	 *
	 * Throws the frame's deferred grammar error (if any) once no
	 * enclosing speculation remains.
	 */
	void commit_speculation();

	/**
	 * \brief Reject the speculative parse from the initiating state
	 *
	 * Used when the speculative child *parsed* but the follow-on token
	 * disproves the reading (type arguments not followed by a call).
	 * Deferred: the unwind and token replay happen after the calling
	 * state returns — return stay().reprocess() and do not consume the
	 * triggering token.
	 */
	void abort_speculation();

	/**
	 * \brief Whether a speculation is currently in flight
	 */
	[[nodiscard]] bool speculating() const noexcept;

	/**
	 * \brief Whether the current token is a replay after a failed
	 *        speculation (cleared by clear_speculation_failure())
	 */
	[[nodiscard]] bool speculation_failed() const noexcept;

	/**
	 * \brief Acknowledge a failed speculation before re-reading
	 */
	void clear_speculation_failure() noexcept;

	/**
	 * \brief Raise a grammar error with Microsoft's deferral semantics
	 *
	 * Grammar errors (rest-not-last, trailing commas, signature
	 * initializers, ...) do not invalidate a speculative reading — the
	 * construct still parses. Outside speculation this throws
	 * immediately; inside, the error is attached to the innermost frame
	 * and thrown when that frame commits (or transferred outward when
	 * an enclosing frame remains). An aborted frame discards it, since
	 * the tokens re-read under a different grammar.
	 */
	void report_grammar_error(std::exception_ptr error);

private:
	static parser_observer* observer_;

	lex::lexer& lexer_;
	lex::lexer::iterator token_iter_;
	lex::lexer::iterator token_end_;
	trivia_index* trivia_index_;
	std::vector<lex::token> pending_trivia_;
	lex::source_location
		last_location_;	 // Track last valid location for EOF errors
	std::optional<lex::token> synthetic_newline_;
	std::optional<lex::token> substituted_token_;
	std::vector<lex::token> injected_tokens_;
	std::optional<rebound_extends_clause> rebound_extends_clause_;
	bool newline_pending_ = false;
	std::vector<std::unique_ptr<state::parser_state>> state_stack_;

	struct speculation {
		/// Stack depth at begin; states above are popped on abort.
		size_t stack_depth;
		/// Tokens consumed since begin, in consumption order.
		std::vector<lex::token> consumed;
		/// The first deferred grammar error, if any (see
		/// report_grammar_error).
		std::exception_ptr deferred_error;
	};
	/// Innermost frame at the back; consumed tokens are recorded into
	/// every active frame.
	std::vector<speculation> speculation_frames_;
	bool speculation_failed_ = false;
	bool speculation_abort_requested_ = false;

	// Internal: replay the speculation buffer and mark the failure.
	void unwind_speculation();

	// Internal: advance token iterator
	void advance_token();

	// Internal: get current token
	const lex::token& current_token() const;

	// Internal: check if at end of tokens
	bool at_token_end() const;

	// Internal: consume token and return it
	lex::token consume_token();

	// Skip trivia tokens and collect them
	void collect_trivia();

	// Flush collected trivia to the trivia index associated with a node
	void flush_trivia(ast::ast_node* node);

	// Handle a complete state_result: pop state, flush trivia, pass to parent.
	// triggering_token is the token that caused completion (nullptr for EOF).
	void handle_complete(state::state_result result,
						 const lex::token* triggering_token);

	// Expect a specific token type or throw
	template <typename TokenType>
	lex::token expect_token(std::string_view token_name);

	// Try to consume a modifier token (returns nullopt if not a modifier)
	std::optional<lex::token> try_consume_modifier();

	// Parse modifiers (any order)
	std::vector<lex::token> parse_modifiers();
};

}  // namespace tscc::parse
