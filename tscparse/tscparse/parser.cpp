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

#include "parser.hpp"
#include <cassert>
#include <utility>
#include <tsclex/tokens/abstract_token.hpp>
#include <tsclex/tokens/async_token.hpp>
#include <tsclex/tokens/comment_token.hpp>
#include <tsclex/tokens/jsdoc_token.hpp>
#include <tsclex/tokens/multiline_comment_token.hpp>
#include <tsclex/tokens/newline_token.hpp>
#include <tsclex/tokens/private_token.hpp>
#include <tsclex/tokens/protected_token.hpp>
#include <tsclex/tokens/public_token.hpp>
#include <tsclex/tokens/readonly_token.hpp>
#include <tsclex/tokens/static_token.hpp>
#include "error/expected_token.hpp"
#include "error/unexpected_end_of_text.hpp"
#include "state/module_scope_state.hpp"
#include "state/state_result.hpp"

using namespace tscc;
using namespace tscc::parse;

parser_observer* parser::observer_ = nullptr;

void parser::set_observer(parser_observer* obs) noexcept {
	observer_ = obs;
}

parser::parser(lex::lexer& lexer, trivia_index* trivia_idx)
	: lexer_(lexer),
	  token_iter_(lexer.begin()),
	  token_end_(lexer.end()),
	  trivia_index_(trivia_idx) {}

std::unique_ptr<ast::source_file_node> parser::parse() {
	auto root = std::make_unique<ast::source_file_node>(lexer_.source());
	state_stack_.emplace_back(
		std::make_unique<state::module_scope_state>(root.get()));

	collect_trivia();

	bool parsing = true;
	while (parsing) {
	while (!at_token_end() || speculation_abort_requested_) {
		if (speculation_abort_requested_) {
			// A state rejected its speculative reading; unwinding here
			// (not inside its own process call) keeps the state alive
			// until it has returned.
			speculation_abort_requested_ = false;
			unwind_speculation();
			continue;
		}
		const auto& token = current_token();
		state::state_result result = [&] {
			if (speculation_frames_.empty()) {
				return state_stack_.back()->process(*this, token);
			}
			// A parse error while speculating rejects the innermost
			// speculative reading instead of the whole parse.
			try {
				return state_stack_.back()->process(*this, token);
			} catch (const parse_error&) {
				if (speculation_frames_.empty()) {
					// A deferred grammar error thrown by the final
					// commit — the reading was accepted; the error is
					// real.
					throw;
				}
				unwind_speculation();
				return state::state_result::stay().reprocess();
			}
		}();
		const bool should_advance = !result.should_reprocess();

		if (should_advance) {
			for (auto& frame : speculation_frames_) {
				frame.consumed.emplace_back(token);
			}
		}

		if (result.is_stay()) {
			if (should_advance) {
				advance_token();
				collect_trivia();
			}
			continue;
		}

		if (result.is_push()) {
			state_stack_.emplace_back(std::move(result).take_child());
			if (observer_) {
				observer_->on_push(*state_stack_[state_stack_.size() - 2],
								   token, *state_stack_.back());
			}
			if (should_advance) {
				advance_token();
				collect_trivia();
			}
			continue;
		}

		if (result.is_complete()) {
			if (!speculation_frames_.empty()) {
				try {
					handle_complete(std::move(result), &token);
				} catch (const parse_error&) {
					if (speculation_frames_.empty()) {
						throw;
					}
					unwind_speculation();
					continue;
				}
			} else {
				handle_complete(std::move(result), &token);
			}
			if (should_advance) {
				advance_token();
				collect_trivia();
			}
			continue;
		}

		if (should_advance) {
			throw std::logic_error("how did I get here?");
		}
	}

	// Handle EOF: unwind any states that can complete at EOF. A failed
	// speculation replays its tokens, so the outer loop resumes.
	parsing = false;
	while (state_stack_.size() > 1) {
		if (auto eof_result = state_stack_.back()->on_eof()) {
			handle_complete(std::move(*eof_result), nullptr);
		} else if (!speculation_frames_.empty()) {
			unwind_speculation();
			parsing = true;
			break;
		} else {
			throw unexpected_end_of_text(last_location_);
		}
	}
	}

	// Flush any remaining trivia as orphaned
	if (trivia_index_) {
		for (auto& tok : pending_trivia_) {
			trivia_index_->emplace(std::move(tok), nullptr,
								   trivia_ref::relationship::orphaned);
		}
	}
	pending_trivia_.clear();

	return root;
}

void parser::advance_token() {
	if (!injected_tokens_.empty()) {
		// Replayed newline tokens must keep their ASI significance.
		newline_pending_ =
			injected_tokens_.back().is<lex::tokens::newline_token>();
		injected_tokens_.pop_back();
		return;
	}
	if (substituted_token_) {
		// Consuming the remainder of a split token also consumes the
		// original compound token beneath it.
		substituted_token_.reset();
		if (token_iter_ != token_end_) {
			newline_pending_ = false;
			last_location_ = token_iter_->location();
			++token_iter_;
		}
		return;
	}
	if (synthetic_newline_) {
		newline_pending_ = true;
		synthetic_newline_.reset();
		return;
	}
	if (token_iter_ != token_end_) {
		newline_pending_ = token_iter_->is<lex::tokens::newline_token>();
		last_location_ = token_iter_->location();
		++token_iter_;
	}
}

bool parser::newline_before_current() const noexcept {
	return newline_pending_;
}

void parser::set_rebound_extends_clause(rebound_extends_clause clause) noexcept {
	rebound_extends_clause_ = std::move(clause);
}

std::optional<parser::rebound_extends_clause>
parser::take_rebound_extends_clause() noexcept {
	return std::exchange(rebound_extends_clause_, std::nullopt);
}

void parser::substitute_current(lex::token replacement) noexcept {
	substituted_token_ = std::move(replacement);
}

void parser::inject_token(lex::token token) {
	injected_tokens_.emplace_back(std::move(token));
}

void parser::begin_speculation() {
	auto& frame = speculation_frames_.emplace_back();
	frame.stack_depth = state_stack_.size();
}

void parser::commit_speculation() {
	// The committed tokens stay recorded in any enclosing frames —
	// they are part of those frames' potential replays.
	std::exception_ptr deferred =
		std::move(speculation_frames_.back().deferred_error);
	speculation_frames_.pop_back();
	if (!deferred) return;
	if (speculation_frames_.empty()) {
		// The reading is now definitive; its grammar error is real.
		std::rethrow_exception(deferred);
	}
	if (!speculation_frames_.back().deferred_error) {
		speculation_frames_.back().deferred_error = std::move(deferred);
	}
}

void parser::report_grammar_error(std::exception_ptr error) {
	if (speculation_frames_.empty()) {
		std::rethrow_exception(error);
	}
	if (!speculation_frames_.back().deferred_error) {
		speculation_frames_.back().deferred_error = std::move(error);
	}
}

void parser::abort_speculation() {
	assert(!speculation_frames_.empty() && "no speculation to abort");
	// Deferred: unwinding pops states above the speculation point, and
	// the calling state may be one of them — it must return first.
	speculation_abort_requested_ = true;
}

bool parser::speculating() const noexcept {
	return !speculation_frames_.empty();
}

bool parser::speculation_failed() const noexcept {
	return speculation_failed_;
}

void parser::clear_speculation_failure() noexcept {
	speculation_failed_ = false;
}

void parser::unwind_speculation() {
	speculation frame = std::move(speculation_frames_.back());
	speculation_frames_.pop_back();
	while (state_stack_.size() > frame.stack_depth) {
		state_stack_.pop_back();
	}
	// The replayed tokens will be re-consumed and re-recorded, so the
	// enclosing frames drop them first to avoid double records.
	for (auto& outer : speculation_frames_) {
		outer.consumed.resize(outer.consumed.size() - frame.consumed.size());
	}
	// Replay in consumption order: the earliest consumed token must be
	// the next one seen, so it goes to the back of the injected stack.
	for (auto it = frame.consumed.rbegin(); it != frame.consumed.rend();
		 ++it) {
		injected_tokens_.emplace_back(std::move(*it));
	}
	speculation_failed_ = true;
}

const lex::token& parser::current_token() const {
	if (!injected_tokens_.empty())
		return injected_tokens_.back();
	if (substituted_token_)
		return *substituted_token_;
	if (synthetic_newline_)
		return *synthetic_newline_;
	return *token_iter_;
}

bool parser::at_token_end() const {
	if (!injected_tokens_.empty() || substituted_token_ ||
		synthetic_newline_)
		return false;
	return token_iter_ == token_end_;
}

lex::token parser::consume_token() {
	lex::token tok = *token_iter_;
	advance_token();
	return tok;
}

void parser::collect_trivia() {
	while (token_iter_ != token_end_) {
		bool is_trivia = token_iter_->visit([&](const auto& tok) {
			using T = std::decay_t<decltype(tok)>;
			if constexpr (std::is_same_v<T, lex::tokens::newline_token>) {
				synthetic_newline_.emplace(
					lex::make_token<lex::tokens::newline_token>(
						token_iter_->location()));

				pending_trivia_.emplace_back(std::move(*token_iter_));
				return true;
			} else if constexpr (std::is_same_v<
									 T, lex::tokens::multiline_comment_token>) {
				if (static_cast<const lex::tokens::multiline_comment_token&>(
						tok)
						.lines()
						.size() > 1)
					synthetic_newline_.emplace(
						lex::make_token<lex::tokens::newline_token>(
							token_iter_->location()));

				pending_trivia_.emplace_back(std::move(*token_iter_));
				return true;
			} else if constexpr (std::is_same_v<T, lex::tokens::jsdoc_token>) {
				if (static_cast<const lex::tokens::jsdoc_token&>(tok)
						.lines()
						.size() > 1)
					synthetic_newline_.emplace(
						lex::make_token<lex::tokens::newline_token>(
							token_iter_->location()));

				pending_trivia_.emplace_back(std::move(*token_iter_));
				return true;
			} else if constexpr (std::is_same_v<T,
												lex::tokens::comment_token>) {
				pending_trivia_.emplace_back(std::move(*token_iter_));
				return true;
			}
			return false;
		});

		if (!is_trivia)
			break;
		last_location_ = token_iter_->location();
		++token_iter_;
	}

	if (token_iter_ == token_end_)
		synthetic_newline_.reset();
}

void parser::flush_trivia(ast::ast_node* node) {
	if (trivia_index_ && node) {
		for (auto& tok : pending_trivia_) {
			trivia_index_->emplace(std::move(tok), node,
								   trivia_ref::relationship::leading);
		}
	}
	pending_trivia_.clear();
}

void parser::handle_complete(state::state_result result,
							 const lex::token* triggering_token) {
	if (result.newline_location()) {
		synthetic_newline_.emplace(lex::make_token<lex::tokens::newline_token>(
			*result.newline_location()));
	}
	auto node = std::move(result).take_node();
	if (observer_) {
		observer_->on_complete(*state_stack_.back(), triggering_token,
							   node.get());
	}
	state_stack_.pop_back();

	while (true) {
		assert(!state_stack_.empty() &&
			   "state stack unexpectedly empty during handle_complete");
		if (state_stack_.empty()) {
			return;
		}

		flush_trivia(node.get());
		auto accept = state_stack_.back()->accept_child(std::move(node));
		if (accept.is_stay()) {
			return;
		}

		node = std::move(accept).take_node();
		if (observer_) {
			observer_->on_cascade(*state_stack_.back(), triggering_token,
								  node.get());
		}
		state_stack_.pop_back();
	}
}

std::optional<lex::token> parser::try_consume_modifier() {
	struct modifier_visitor {
		parser& p;

		std::optional<lex::token> operator()(const lex::tokens::public_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(
			const lex::tokens::private_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(
			const lex::tokens::protected_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(const lex::tokens::static_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(
			const lex::tokens::readonly_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(
			const lex::tokens::abstract_token&) {
			return p.consume_token();
		}

		std::optional<lex::token> operator()(const lex::tokens::async_token&) {
			return p.consume_token();
		}

		// Not a modifier
		std::optional<lex::token> operator()(const lex::tokens::basic_token&) {
			return std::nullopt;
		}
	};

	return current_token().visit(modifier_visitor{*this});
}

std::vector<lex::token> parser::parse_modifiers() {
	std::vector<lex::token> modifiers;

	while (auto modifier = try_consume_modifier()) {
		modifiers.emplace_back(std::move(*modifier));
	}

	return modifiers;
}

template <typename TokenType>
lex::token parser::expect_token(std::string_view token_name) {
	if (at_token_end()) {
		throw expected_token(last_location_, token_name, "EOF");
	}

	if (!current_token().is<TokenType>()) {
		throw expected_token(current_token().location(), token_name,
							 current_token()->to_string());
	}

	return consume_token();
}
