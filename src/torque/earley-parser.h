// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_EARLEY_PARSER_H_
#define V8_TORQUE_EARLEY_PARSER_H_

#include <map>
#include <vector>

#include "src/base/optional.h"
#include "src/torque/contextual.h"
#include "src/torque/source-positions.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class Symbol;
class Item;

class ParseResultHolderBase {
 public:
  enum class TypeId;
  virtual ~ParseResultHolderBase() = default;
  template <class T>
  T& Cast();
  template <class T>
  const T& Cast() const;

 protected:
  explicit ParseResultHolderBase(TypeId type_id) : type_id_(type_id) {
    // MSVC wrongly complains about type_id_ being an unused private field.
    USE(type_id_);
  }

 private:
  const TypeId type_id_;
};

using ParseResultTypeId = ParseResultHolderBase::TypeId;

template <class T>
class ParseResultHolder : public ParseResultHolderBase {
 public:
  explicit ParseResultHolder(T value)
      : ParseResultHolderBase(id), value_(std::move(value)) {}

 private:
  static const TypeId id;
  friend class ParseResultHolderBase;
  T value_;
};

template <class T>
T& ParseResultHolderBase::Cast() {
  CHECK_EQ(ParseResultHolder<T>::id, type_id_);
  return static_cast<ParseResultHolder<T>*>(this)->value_;
}

template <class T>
const T& ParseResultHolderBase::Cast() const {
  CHECK_EQ(ParseResultHolder<T>::id, type_id_);
  return static_cast<const ParseResultHolder<T>*>(this)->value_;
}

class ParseResult {
 public:
  template <class T>
  explicit ParseResult(T x) : value_(new ParseResultHolder<T>(std::move(x))) {}

  template <class T>
  T& Cast() {
    return value_->Cast<T>();
  }
  template <class T>
  const T& Cast() const {
    return value_->Cast<T>();
  }

 private:
  std::unique_ptr<ParseResultHolderBase> value_;
};

struct MatchedInput : ContextualClass<MatchedInput> {
  MatchedInput(std::string::const_iterator begin,
               std::string::const_iterator end, SourcePosition pos)
      : begin(begin), end(end), pos(pos) {}
  std::string::const_iterator begin;
  std::string::const_iterator end;
  SourcePosition pos;
  std::string ToString() const { return {begin, end}; }
};

struct LexerResult {
  std::vector<Symbol*> token_symbols;
  std::vector<MatchedInput> token_contents;
};

using Action =
    base::Optional<ParseResult> (*)(std::vector<ParseResult> child_results);

inline base::Optional<ParseResult> DefaultAction(
    std::vector<ParseResult> child_results) {
  if (child_results.empty()) return base::nullopt;
  CHECK_EQ(1, child_results.size());
  return std::move(child_results.at(0));
}

// The right-hand side of a rule, which is a list of symbols together with an
// associated action.
class Production final {
 public:
  explicit Production(std::vector<Symbol*> symbols,
                      Action action = DefaultAction)
      : symbols_(std::move(symbols)), action_(std::move(action)) {}

  size_t size() const { return symbols_.size(); }
  Symbol* At(size_t mark) const {
    DCHECK_LT(mark, size());
    return symbols_[mark];
  }

  base::Optional<ParseResult> RunAction(const Item* completed_item,
                                        const LexerResult& tokens) const;

  Production& WithAction(Action action) {
    action_ = std::move(action);
    return *this;
  }

 private:
  std::vector<Symbol*> symbols_;
  Action action_;
};

// A Symbol represents a terminal or a non-terminal of the grammar.
// It stores a list of productions, which form the rules with this symbol as the
// left-hand side.
// Terminals have an empty list of productions, they are created by the Lexer
// instead.
// A Symbol has a list of right-hand sides (we called productions), which
// together with the symbol form a set of rules of the grammar.
// Each production can have an action attached to it, which is executed after
// the parsing is finished.
// Symbols need to reside at stable memory addresses, because the addresses are
// used in the parser.
class Symbol {
 public:
  Symbol(Symbol&&) = default;
  Symbol& operator=(Symbol&&) = default;
  Symbol(std::initializer_list<Production> productions = {}) {
    for (const Production& production : productions) {
      AddProduction(production);
    }
  }

  bool IsTerminal() const { return productions_.empty(); }
  Production* production(size_t index) const {
    return productions_[index].get();
  }
  size_t production_number() const { return productions_.size(); }

  void AddProduction(const Production& production) {
    productions_.push_back(base::make_unique<Production>(production));
  }

  base::Optional<ParseResult> RunAction(const Item* item,
                                        const LexerResult& tokens);

 private:
  std::vector<std::unique_ptr<Production>> productions_;
};

// Items are the core datastructure of Earley's algorithm.
// They consist of a (partially) matched rule (consisting of a left-hand side
// and a right-hand side), a marked position inside of the right-hand side of
// the rule (traditionally written as a dot) and an input range from {start} to
// {pos} that matches the symbols of the right-hand side that are left of the
// mark. In addition, they store a child and a left-sibling pointer to
// reconstruct the AST in the end.
class Item {
 public:
  Item(Symbol* left, const Production* right, size_t mark, size_t start,
       size_t pos)
      : left_(left), right_(right), mark_(mark), start_(start), pos_(pos) {
    DCHECK_LE(mark_, right_->size());
  }

  // A complete item has the mark at the right end, which means the input range
  // matches the complete rule.
  bool IsComplete() const {
    DCHECK_LE(mark_, right_->size());
    return mark_ == right_->size();
  }

  // The symbol right after the mark is expected at {pos} for this item to
  // advance.
  Symbol* NextSymbol() const {
    DCHECK(!IsComplete());
    DCHECK_LT(mark_, right_->size());
    return right_->At(mark_);
  }

  // We successfully parsed NextSymbol() between {pos} and {new_pos}.
  // If NextSymbol() was a non-terminal, then {child} is a pointer to a
  // completed item for this parse.
  // We create a new item, which moves the mark one forward.
  Item Advance(size_t new_pos, const Item* child = nullptr) const {
    if (child) {
      DCHECK(child->IsComplete());
      DCHECK_EQ(pos(), child->start());
      DCHECK_EQ(new_pos, child->pos());
      DCHECK_EQ(NextSymbol(), child->left());
    }
    Item result(left_, right_, mark_ + 1, start_, new_pos);
    result.prev_ = this;
    result.child_ = child;
    return result;
  }

  // Collect the items representing the AST children of this completed item.
  std::vector<const Item*> Children() const;
  // The matched input separated according to the next branching AST level.
  std::string SplitByChildren(const LexerResult& tokens) const;
  // Check if {other} results in the same AST as this Item.
  void CheckAmbiguity(const Item& other, const LexerResult& tokens) const;

  MatchedInput GetMatchedInput(const LexerResult& tokens) const {
    return {tokens.token_contents[start_].begin,
            start_ == pos_ ? tokens.token_contents[start_].begin
                           : tokens.token_contents[pos_ - 1].end,
            tokens.token_contents[start_].pos};
  }

  // We exclude {prev_} and {child_} from equality and hash computations,
  // because they are just globally unique data associated with an item.
  bool operator==(const Item& other) const {
    return left_ == other.left_ && right_ == other.right_ &&
           mark_ == other.mark_ && start_ == other.start_ && pos_ == other.pos_;
  }

  friend size_t hash_value(const Item& i) {
    return base::hash_combine(i.left_, i.right_, i.mark_, i.start_, i.pos_);
  }

  Symbol* left() const { return left_; }
  const Production* right() const { return right_; }
  size_t pos() const { return pos_; }
  size_t start() const { return start_; }

 private:
  Symbol* left_;
  const Production* right_;
  size_t mark_;
  size_t start_;
  size_t pos_;

  const Item* prev_ = nullptr;
  const Item* child_ = nullptr;
};

inline base::Optional<ParseResult> Symbol::RunAction(
    const Item* item, const LexerResult& tokens) {
  DCHECK(item->IsComplete());
  DCHECK_EQ(item->left(), this);
  return item->right()->RunAction(item, tokens);
}

const Item* RunEarleyAlgorithm(
    Symbol* start, const LexerResult& tokens,
    std::unordered_set<Item, base::hash<Item>>* processed);

inline base::Optional<ParseResult> ParseTokens(Symbol* start,
                                               const LexerResult& tokens) {
  std::unordered_set<Item, base::hash<Item>> table;
  const Item* final_item = RunEarleyAlgorithm(start, tokens, &table);
  return start->RunAction(final_item, tokens);
}

// The lexical syntax is dynamically defined while building the grammar by
// adding patterns and keywords to the Lexer.
// The term keyword here can stand for any fixed character sequence, including
// operators and parentheses.
// Each pattern or keyword automatically gets a terminal symbol associated with
// it. These symbols form the result of the lexing.
// Patterns and keywords are matched using the longest match principle. If the
// longest matching pattern coincides with a keyword, the keyword symbol is
// chosen instead of the pattern.
// In addition, there is a single whitespace pattern which is consumed but does
// not become part of the token list.
class Lexer {
 public:
  using InputPosition = std::string::const_iterator;
  // Functions to define patterns. They try to match starting from {pos}. If
  // successful, they return true and advance {pos}. Otherwise, {pos} stays
  // unchanged.
  using PatternFunction = bool (*)(InputPosition* pos);

  void SetWhitespace(PatternFunction whitespace) {
    match_whitespace_ = whitespace;
  }

  Symbol* Pattern(PatternFunction pattern) { return &patterns_[pattern]; }
  Symbol* Token(const std::string& keyword) { return &keywords_[keyword]; }
  LexerResult RunLexer(const std::string& input);

 private:
  PatternFunction match_whitespace_ = [](InputPosition*) { return false; };
  std::map<PatternFunction, Symbol> patterns_;
  std::map<std::string, Symbol> keywords_;
  Symbol* MatchToken(InputPosition* pos, const std::string& input);
};

// A grammar can have a result, which is the results of the start symbol.
// Grammar is intended to be subclassed, with Symbol members forming the
// mutually recursive rules of the grammar.
class Grammar {
 public:
  using InputPosition = Lexer::InputPosition;
  using PatternFunction = Lexer::PatternFunction;

  explicit Grammar(Symbol* start) : start_(start) {}

  base::Optional<ParseResult> Parse(const std::string& input) {
    LexerResult tokens = lexer().RunLexer(input);
    return ParseTokens(start_, tokens);
  }

 protected:
  Symbol* Token(const std::string& s) { return lexer_.Token(s); }
  Symbol* Pattern(PatternFunction pattern) { return lexer_.Pattern(pattern); }
  void SetWhitespace(PatternFunction ws) { lexer_.SetWhitespace(ws); }

  template <class... Symbols>
  Production Rule(Symbols*... symbols) {
    return Production{std::vector<Symbol*>{symbols...}};
  }

  // NewSymbol() allocates a fresh symbol and stores it in the current grammar.
  // This is necessary to define helpers that create new symbols.
  Symbol* NewSymbol(Symbol s = Symbol{}) {
    Symbol* result = new Symbol(std::move(s));
    generated_symbols_.push_back(std::unique_ptr<Symbol>(result));
    return result;
  }

  // Helper functions to define lexer patterns. If they match, they return true
  // and advance {pos}. Otherwise, {pos} is unchanged.
  static bool MatchChar(int (*char_class)(int), InputPosition* pos);
  static bool MatchChar(bool (*char_class)(char), InputPosition* pos);
  static bool MatchAnyChar(InputPosition* pos);
  static bool MatchString(const char* s, InputPosition* pos);

  // The action MatchInput() produces the input matched by the production as
  // result.
  static base::Optional<ParseResult> YieldMatchedInput(
      std::vector<ParseResult> child_results) {
    return ParseResult{MatchedInput::Get().ToString()};
  }

  // Create a new symbol to parse the given sequence of symbols.
  // At most one of the symbols can return a result.
  template <class... Symbols>
  Symbol* Sequence(Symbols*... symbols) {
    return NewSymbol(Symbol{Rule(symbols...)});
  }

  template <class T, T value>
  static base::Optional<ParseResult> YieldIntegralConstant(
      std::vector<ParseResult> child_results) {
    DCHECK_EQ(0, child_results.size());
    return ParseResult{value};
  }

  template <class T>
  static base::Optional<ParseResult> YieldDefaultValue(
      std::vector<ParseResult> child_results) {
    DCHECK_EQ(0, child_results.size());
    return ParseResult{T{}};
  }

  template <class From, class To>
  static base::Optional<ParseResult> CastParseResult(
      std::vector<ParseResult> child_results) {
    DCHECK_EQ(1, child_results.size());
    To result = std::move(child_results[0].Cast<From>());
    return ParseResult{std::move(result)};
  }

  // Try to parse {s} and return the result of type {Result} casted to {T}.
  // Otherwise, the result is a default-constructed {T}.
  template <class T, class Result = T>
  Symbol* TryOrDefault(Symbol* s) {
    return NewSymbol(Symbol{Rule(s).WithAction(CastParseResult<Result, T>),
                            Rule().WithAction(YieldDefaultValue<T>)});
  }

  // For example, NonemptyList(Token("A"), Token(",")) parses any of
  // A or A,A or A,A,A and so on.
  template <class T>
  Symbol* NonemptyList(Symbol* element,
                       base::Optional<Symbol*> separator = {}) {
    auto SingletonVector = [](std::vector<ParseResult> child_results)
        -> base::Optional<ParseResult> {
      DCHECK_EQ(1, child_results.size());
      T x = std::move(child_results[0].Cast<T>());
      std::vector<T> result;
      result.push_back(std::move(x));
      return ParseResult{std::move(result)};
    };
    auto AppendVector = [](std::vector<ParseResult> child_results)
        -> base::Optional<ParseResult> {
      DCHECK_EQ(2, child_results.size());
      std::vector<T> l = std::move(child_results[0].Cast<std::vector<T>>());
      T x = std::move(child_results[1].Cast<T>());
      l.push_back(std::move(x));
      return ParseResult{std::move(l)};
    };
    Symbol* list = NewSymbol();
    if (separator) {
      *list = Symbol{Rule(element).WithAction(SingletonVector),
                     Rule(list, *separator, element).WithAction(AppendVector)};
    } else {
      *list = Symbol{Rule(element).WithAction(SingletonVector),
                     Rule(list, element).WithAction(AppendVector)};
    }
    return list;
  }

  template <class T>
  Symbol* List(Symbol* element, base::Optional<Symbol*> separator = {}) {
    return TryOrDefault<std::vector<T>>(NonemptyList<T>(element, separator));
  }

  template <class T>
  Symbol* Optional(Symbol* x) {
    return TryOrDefault<base::Optional<T>, T>(x);
  }

  Symbol* CheckIf(Symbol* x) {
    return NewSymbol(
        Symbol{Rule(x).WithAction(YieldIntegralConstant<bool, true>),
               Rule().WithAction(YieldIntegralConstant<bool, false>)});
  }

  Lexer& lexer() { return lexer_; }

 private:
  Lexer lexer_;
  std::vector<std::unique_ptr<Symbol>> generated_symbols_;
  Symbol* start_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_EARLEY_PARSER_H_
