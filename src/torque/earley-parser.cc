// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/earley-parser.h"
#include "src/torque/ast.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

namespace {

void UpdateSourcePosition(Lexer::InputPosition from, Lexer::InputPosition to,
                          int* line, int* column) {
  while (from != to) {
    if (*from == '\n') {
      *line += 1;
      *column = 0;
    } else {
      *column += 1;
    }
    ++from;
  }
}

}  // namespace

std::vector<const Item*> Item::Children() const {
  std::vector<const Item*> children;
  const Item* current = this;
  while (current->prev_) {
    children.push_back(current->child_);
    current = current->prev_;
  }
  // The above loop collects the cild nodes in reversed order.
  std::reverse(children.begin(), children.end());
  return children;
}

std::string Item::SplitByChildren(const LexerResult& tokens) const {
  if (right_->size() == 1) {
    if (const Item* child = Children()[0])
      return child->SplitByChildren(tokens);
  }
  std::stringstream s;
  bool first = true;
  for (const Item* item : Children()) {
    if (!item) continue;
    if (!first) s << "  ";
    s << std::string(item->GetMatchedInput(tokens));
    first = false;
  }
  return s.str();
}

void Item::CheckAmbiguity(const Item& other, const LexerResult& tokens) const {
  DCHECK(*this == other);
  if (child_ != other.child_) {
    std::stringstream s;
    s << "Ambiguous grammer productions for \""
      << std::string(child_->GetMatchedInput(tokens)) << "\":\n   "
      << child_->SplitByChildren(tokens) << "\nvs\n   "
      << other.child_->SplitByChildren(tokens);
    ReportError(s.str());
  }
  if (prev_ != other.prev_) {
    std::stringstream s;
    s << "Ambiguous grammer productions for \""
      << std::string(GetMatchedInput(tokens)) << "\":\n   "
      << SplitByChildren(tokens) << "  ...\nvs\n   "
      << other.SplitByChildren(tokens) << "  ...";
    ReportError(s.str());
  }
}

LexerResult Lexer::RunLexer(const std::string& input) {
  LexerResult result;
  InputPosition pos = input.begin();
  InputPosition token_start = pos;
  int line = 0;
  int column = 0;
  match_whitespace_(&pos);
  while (pos != input.end()) {
    UpdateSourcePosition(token_start, pos, &line, &column);
    token_start = pos;
    Symbol<>* symbol = MatchToken(&pos, input);
    if (!symbol) {
      CurrentSourcePosition::Scope scope(
          SourcePosition{CurrentSourceFile::Get(), line, column});
      ReportError("Lexer Error: unknown token " +
                  StringLiteralQuote(std::string(
                      token_start, std::min(token_start + 10, input.end()))));
    }
    result.symbols.push_back(symbol);
    result.positions.push_back({token_start, pos, line, column});
    match_whitespace_(&pos);
  }
  UpdateSourcePosition(token_start, pos, &line, &column);
  result.positions.push_back({pos, pos, line, column});
  return result;
}

Symbol<>* Lexer::MatchToken(InputPosition* pos, const std::string& input) {
  InputPosition token_start = *pos;
  Symbol<>* symbol = nullptr;
  // Find longest matching pattern.
  for (std::pair<const PatternFunction, Symbol<>>& pair : patterns_) {
    InputPosition token_end = token_start;
    PatternFunction matchPattern = pair.first;
    if (matchPattern(&token_end) && token_end > *pos) {
      *pos = token_end;
      symbol = &pair.second;
    }
  }
  // Check if matched pattern coincides with a keyword. Prefer the keyword in
  // this case.
  if (*pos != token_start) {
    auto found_keyword = keywords_.find(std::string(token_start, *pos));
    if (found_keyword != keywords_.end()) {
      return &found_keyword->second;
    }
    return symbol;
  }
  // Now check for a keyword (that doesn't overlap with a pattern).
  // Iterate from the end to ensure that if one keyword is a prefix of another,
  // we first try to match the longer one.
  for (auto it = keywords_.rbegin(); it != keywords_.rend(); ++it) {
    const std::string& keyword = it->first;
    if (*pos - input.begin() + keyword.size() > input.size()) continue;
    if (keyword == std::string(*pos, *pos + keyword.size())) {
      *pos += keyword.size();
      return &it->second;
    }
  }
  return nullptr;
}

// This is an implementation of Earley's parsing algorithm
// (https://en.wikipedia.org/wiki/Earley_parser).
const Item* RunEarleyAlgorithm(
    SymbolBase* start, const LexerResult& tokens,
    std::unordered_set<Item, base::hash<Item>>* processed) {
  std::vector<Item> worklist;
  std::vector<Item> future_items;
  CurrentSourcePosition::Scope source_position(
      SourcePosition{CurrentSourceFile::Get(), 0, 0});
  std::vector<const Item*> completed_items;
  std::unordered_map<std::pair<size_t, SymbolBase*>, std::set<const Item*>,
                     base::hash<std::pair<size_t, SymbolBase*>>>
      waiting;

  std::vector<const Item*> debug_trace;

  // Start with one top_level symbol mapping to the start symbol of the grammar.
  // This simplifies things because the start symbol might have several
  // productions.
  SymbolBase top_level;
  top_level.AddProduction(
      std::unique_ptr<ProductionBase>(new ProductionBase({start})));

  worklist.push_back(Item{&top_level, top_level.production(0), 0, 0, 0});
  while (!worklist.empty()) {
    // std::pair<std::unordered_set<Item, base::hash<Item>>::iterator>
    auto insert_result = processed->insert(worklist.back());
    const Item& item = *insert_result.first;
    MatchedInput last_token = tokens.positions[item.pos()];
    CurrentSourcePosition::Get() = SourcePosition{
        CurrentSourceFile::Get(), last_token.line, last_token.column};
    bool is_new = insert_result.second;
    if (!is_new) item.CheckAmbiguity(worklist.back(), tokens);
    worklist.pop_back();
    if (is_new) {
      debug_trace.push_back(&item);
      if (item.IsComplete()) {
        // Success: Check if the {top_level} production matches the complete
        // input.
        if (item.left() == &top_level && item.pos() == tokens.symbols.size()) {
          assert(item.start() == 0);
          return item.Children()[0];
        }
        // 'Complete' phase: Advance all items that were waiting to match this
        // symbol next.
        for (const Item* parent : waiting[{item.start(), item.left()}]) {
          worklist.push_back(parent->Advance(item.pos(), &item));
        }
      } else {
        SymbolBase* next = item.NextSymbol();
        // 'Scan' phase: Check if {next} is the next symbol in the input (this
        // is never the case if {next} is a non-terminal).
        if (item.pos() < tokens.symbols.size() &&
            tokens.symbols[item.pos()] == next) {
          future_items.push_back(item.Advance(item.pos() + 1, nullptr));
        }
        // 'Predict' phase: Add items for every production of the non-terminal.
        if (!next->IsTerminal()) {
          // Remember that this item is waiting for completion with {next}.
          waiting[{item.pos(), next}].insert(&item);
        }
        for (size_t i = 0; i < next->production_number(); ++i) {
          ProductionBase* production = next->production(i);
          auto already_completed = processed->find(Item{
              next, production, production->size(), item.pos(), item.pos()});
          // As discussed in section 3 of
          //    Aycock, John, and R. Nigel Horspool. "Practical earley parsing."
          //    The Computer Journal 45.6 (2002): 620-630.
          // Earley parsing has the following problem with epsilon productions:
          // When we complete an item that started at the current position
          // (that is, it matched zero tokens), we might not yet have
          // predicted all items it can complete with. Thus we check for the
          // existence of such items here and complete them immediately.
          if (already_completed != processed->end()) {
            worklist.push_back(item.Advance(item.pos(), &*already_completed));
          } else {
            worklist.push_back(
                Item{next, production, 0, item.pos(), item.pos()});
          }
        }
      }
    }
    if (worklist.empty()) std::swap(worklist, future_items);
  }
  std::string reason;
  const Item& last_item = *debug_trace.back();
  if (last_item.pos() < tokens.symbols.size()) {
    std::string next_token = tokens.positions[last_item.pos()];
    reason = "unexpected token \"" + next_token + "\"";
  } else {
    reason = "unexpected end of input";
  }
  ReportError("Parser Error: " + reason);
}

// static
bool GrammarBase::MatchClass(int (*char_class)(int), InputPosition* pos) {
  if (**pos && char_class(static_cast<unsigned char>(**pos))) {
    ++*pos;
    return true;
  }
  return false;
}

// static
bool GrammarBase::MatchClass(bool (*char_class)(char), InputPosition* pos) {
  if (**pos && char_class(**pos)) {
    ++*pos;
    return true;
  }
  return false;
}

// static
bool GrammarBase::MatchString(const char* s, InputPosition* pos) {
  InputPosition current = *pos;
  while (*s && *s == *current) {
    ++s;
    ++current;
  }
  if (*s == 0) {
    *pos = current;
    return true;
  }
  return false;
}

// static
bool GrammarBase::MatchAnyChar(InputPosition* pos) {
  return MatchClass([](char c) { return true; }, pos);
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
