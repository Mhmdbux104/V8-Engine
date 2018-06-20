// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_EARLEY_PARSER_H_
#define V8_TORQUE_EARLEY_PARSER_H_

#include <algorithm>
#include <cassert>
#include <deque>
#include <iostream>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "src/base/functional.h"
#include "src/base/optional.h"
#include "src/base/template-utils.h"
#include "src/torque/contextual.h"
#include "src/torque/source-positions.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class SymbolBase;

template <class... Result>
class Symbol;

struct MatchedInput : ContextualClass<MatchedInput> {
  MatchedInput(std::string::const_iterator begin,
               std::string::const_iterator end, int line, int column)
      : begin(begin), end(end), line(line), column(column) {}
  std::string::const_iterator begin;
  std::string::const_iterator end;
  int line;
  int column;
  operator std::string() const { return {begin, end}; }
};

struct LexerResult {
  std::vector<Symbol<>*> symbols;
  std::vector<MatchedInput> positions;
};

template <class T, class... Args>
std::vector<T> MakeVector(Args... args) {
  std::vector<T> result;
  USE((result.push_back(std::forward<Args>(args)), 0)...);
  return result;
}

class ProductionBase {
 public:
  explicit ProductionBase(std::vector<SymbolBase*> symbols)
      : symbols_(std::move(symbols)) {}
  virtual ~ProductionBase() {}

  size_t size() const { return symbols_.size(); }
  SymbolBase* At(size_t mark) const {
    DCHECK_LT(mark, size());
    return symbols_[mark];
  }

 private:
  std::vector<SymbolBase*> symbols_;
};

class SymbolBase {
 public:
  SymbolBase() {}
  SymbolBase(SymbolBase&&) = default;
  SymbolBase& operator=(SymbolBase&&) = default;
  virtual ~SymbolBase() {}

  bool IsTerminal() const { return productions_.empty(); }
  ProductionBase* production(size_t index) const {
    return productions_[index].get();
  }
  size_t production_number() const { return productions_.size(); }

  void AddProduction(std::unique_ptr<ProductionBase> production) {
    productions_.push_back(std::move(production));
  }

 private:
  std::vector<std::unique_ptr<ProductionBase>> productions_;
};

class Item {
 public:
  Item(SymbolBase* left, const ProductionBase* right, size_t mark, size_t start,
       size_t pos)
      : left_(left), right_(right), mark_(mark), start_(start), pos_(pos) {
    DCHECK_LE(mark_, right_->size());
  }

  bool IsComplete() const {
    DCHECK_LE(mark_, right_->size());
    return mark_ == right_->size();
  }

  SymbolBase* NextSymbol() const {
    DCHECK(!IsComplete());
    DCHECK_LT(mark_, right_->size());
    return right_->At(mark_);
  }

  Item Advance(size_t new_pos, const Item* child) const {
    Item result(left_, right_, mark_ + 1, start_, new_pos);
    result.prev_ = this;
    result.child_ = child;
    return result;
  }

  size_t ProductionIndex() const {
    for (size_t index = 0; index < left_->production_number(); ++index) {
      if (left_->production(index) == right_) return index;
    }
    UNREACHABLE();
  }

  std::vector<const Item*> Children() const;
  std::string SplitByChildren(const LexerResult& tokens) const;
  void CheckAmbiguity(const Item& other, const LexerResult& tokens) const;

  MatchedInput GetMatchedInput(const LexerResult& tokens) const {
    if (start_ == pos_)
      return {tokens.positions[start_].begin, tokens.positions[start_].begin,
              tokens.positions[start_].line, tokens.positions[start_].column};
    return {tokens.positions[start_].begin, tokens.positions[pos_ - 1].end,
            tokens.positions[start_].line, tokens.positions[start_].column};
  }

  bool operator==(const Item& other) const {
    return left_ == other.left_ && right_ == other.right_ &&
           mark_ == other.mark_ && start_ == other.start_ && pos_ == other.pos_;
  }

  friend size_t hash_value(const Item& i) {
    return base::hash_combine(i.left_, i.right_, i.mark_, i.start_, i.pos_);
  }

  SymbolBase* left() const { return left_; }
  size_t pos() const { return pos_; }
  size_t start() const { return start_; }

 private:
  SymbolBase* left_;
  const ProductionBase* right_;
  size_t mark_;
  size_t start_;
  size_t pos_;

  const Item* prev_ = nullptr;
  const Item* child_ = nullptr;
};

const Item* RunEarleyAlgorithm(
    SymbolBase* start, const LexerResult& tokens,
    std::unordered_set<Item, base::hash<Item>>* processed);

template <class... Ts>
struct pack_as_type {
  static_assert(sizeof...(Ts) <= 1, "");
};
template <class T>
struct pack_as_type<T> {
  using type = T;
};
template <>
struct pack_as_type<> {
  using type = void;
};

template <class Result>
class Production;

template <class... Symbols>
class SymbolSequence;

template <class Result, class Action, class... Symbols>
class ProductionWithAction;

// A Symbol is a terminal or non-terminal of the context free Grammar.
// A Symbol has a list of right-hand sides of productions, which together with
// the symbol form a set of rules of the grammar.
// Each production can have an action attached to it, which is executed after
// the parsing is finished. All productions of a symbol must have actions with
// the same return type.
// We only use Symbol<> and Symbol<T>. For Symbol<>, the actions have return
// type void. For Symbol<T>, the actions have the non-void return type T.
// Symbols need to reside at stable memory addresses, because the addresses are
// used in the parser.
template <class... Results>
class Symbol : public SymbolBase {
 public:
  static_assert(sizeof...(Results) <= 1,
                "Symbols cannot have multiple results.");
  using Result = typename pack_as_type<Results...>::type;

  Symbol() {}
  Symbol(Symbol&&) = default;
  Symbol& operator=(Symbol&&) = default;
  template <class... Args>
  explicit Symbol(Args... args) {
    USE((AddProduction(std::move(args)), 0)...);
  }

  void AddProduction(std::unique_ptr<Production<Result>> prod) {
    SymbolBase::AddProduction(std::move(prod));
  }
  template <class Action, class... Symbols>
  void AddProduction(std::pair<SymbolSequence<Symbols...>, Action> production);
  template <class... Symbols>
  void AddProduction(SymbolSequence<Symbols...> seq);

  Result RunAction(const Item* item, const LexerResult& tokens) {
    DCHECK(item->IsComplete());
    DCHECK_EQ(item->left(), this);
    return production(item->ProductionIndex())->RunAction(item, tokens);
  }

 private:
  Production<Result>* production(size_t index) {
    return static_cast<Production<Result>*>(SymbolBase::production(index));
  }
};

template <class... Ts>
struct type_list {
  template <class... Prefix>
  using AppendLeft = type_list<Prefix..., Ts...>;
};

// A dummy result to suppress subsequent C++ compile errors.
struct SuppressCompileErrors {
  template <class T>
  operator T() const {
    return std::declval<T>();
  }
  template <class... Prefix>
  using AppendLeft = SuppressCompileErrors;
};

template <class... Symbols>
struct accumulate_symbol_results {
  using type = SuppressCompileErrors;
};
template <>
struct accumulate_symbol_results<> {
  using type = type_list<>;
};
template <class... Ts, class... Rest>
struct accumulate_symbol_results<Symbol<Ts...>, Rest...> {
  using type = typename accumulate_symbol_results<
      Rest...>::type::template AppendLeft<Ts...>;
};

template <class Action, class Results>
struct apply_to_result_list {};
template <class Action, class... Results>
struct apply_to_result_list<Action, type_list<Results...>> {
  using type = decltype(std::declval<Action>()(std::declval<Results>()...));
};
template <class Action>
struct apply_to_result_list<Action, SuppressCompileErrors> {
  using type = SuppressCompileErrors;
};

template <class Action, class... Symbols>
using InferProductionResultType = typename apply_to_result_list<
    Action, typename accumulate_symbol_results<Symbols...>::type>::type;

template <class Action, class... Symbols>
using InferSymbolType = typename std::conditional<
    std::is_same<void, InferProductionResultType<Action, Symbols...>>::value,
    Symbol<>, Symbol<InferProductionResultType<Action, Symbols...>>>::type;

struct DefaultAction {
  void operator()() const {}
  template <class T>
  T operator()(T x) const {
    return x;
  }
  template <class T1, class T2>
  std::pair<T1, T2> operator()(T1 x1, T2 x2) {
    return {std::move(x1), std::move(x2)};
  }
  template <class T1, class T2, class T3, class... Rest>
  std::tuple<T1, T2, T3, Rest...> operator()(T1 x1, T2 x2, T3 x3,
                                             Rest... rest) const {
    return {std::move(x1), std::move(x2), std::move(x3), std::move(rest)...};
  }
};

template <class... Symbols>
class SymbolSequence {
 public:
  explicit SymbolSequence(Symbols*... symbols) {
    symbols_ = {static_cast<SymbolBase*>(symbols)...};
  }

  const std::vector<SymbolBase*>& UntypedSymbols() const { return symbols_; }

  template <class F>
  std::pair<SymbolSequence, F> Action(F f) const {
    return {*this, std::move(f)};
  }

 private:
  std::vector<SymbolBase*> symbols_;
};

template <class Result>
class Production : public ProductionBase {
 public:
  virtual Result RunAction(const Item* completed_item,
                           const LexerResult& tokens) = 0;

  explicit Production(std::vector<SymbolBase*> sequence)
      : ProductionBase(sequence) {}
};

template <class Action, class Result>
struct RecurseOnChildren {
  const Item* parent;
  const std::vector<const Item*>& children;
  Action* action;
  const LexerResult& tokens;

  // Base case: Build AST node from the collected arguments.
  template <class... Args>
  Result RunAction(size_t child_index, type_list<>, Args... collected_args) {
    DCHECK_EQ(children.size(), child_index);
    MatchedInput::Scope matched_scope(parent->GetMatchedInput(tokens));
    CurrentSourcePosition::Scope pos_scope(
        SourcePosition{CurrentSourceFile::Get(), MatchedInput::Get().line,
                       MatchedInput::Get().column});
    return (*action)(std::move(collected_args)...);
  }

  // Child has no result: Process the node but don't use result.
  template <class... Symbols, class... Args>
  Result RunAction(size_t child_index, type_list<Symbol<>, Symbols...>,
                   Args... collected_args) {
    if (const Item* child = children[child_index]) {
      Symbol<>* symbol = static_cast<Symbol<>*>(child->left());
      symbol->RunAction(child, tokens);
    }
    return RunAction(child_index + 1, type_list<Symbols...>(),
                     std::move(collected_args)...);
  }

  // Recursive case: Build AST for child and collect result as an argument.
  template <class T, class... Symbols, class... Args>
  Result RunAction(size_t child_index, type_list<Symbol<T>, Symbols...>,
                   Args... collected_args) {
    const Item* child = children[child_index];
    Symbol<T>* symbol = static_cast<Symbol<T>*>(child->left());
    return RunAction(child_index + 1, type_list<Symbols...>(),
                     std::move(collected_args)...,
                     symbol->RunAction(child, tokens));
  }
};

template <class Result, class Action, class... Symbols>
class ProductionWithAction : public Production<Result> {
 public:
  using InferredResult = InferProductionResultType<Action, Symbols...>;
  ProductionWithAction(SymbolSequence<Symbols...> symbols, Action action)
      : Production<Result>(symbols.UntypedSymbols()), action_(action) {}

 private:
  Action action_;

  Result RunAction(const Item* completed_item,
                   const LexerResult& tokens) override {
    // Avoid lengthy compile errors by using a dummy implementation if no or a
    // wrong result was inferred.
    return RunActionInternal(
        completed_item, tokens, std::integral_constant < bool,
        std::is_convertible<InferredResult, Result>::value &&
            !std::is_same<InferredResult, SuppressCompileErrors>::value > ());
  }

  Result RunActionInternal(const Item* completed_item,
                           const LexerResult& tokens, std::true_type) {
    std::vector<const Item*> children = completed_item->Children();
    return RecurseOnChildren<Action, Result>{completed_item, children, &action_,
                                             tokens}
        .RunAction(0, type_list<Symbols...>());
  }

  Result RunActionInternal(const Item* completed_item,
                           const LexerResult& tokens, std::false_type) {
    return std::declval<InferredResult>();
  }
};

template <class... Results>
template <class... Symbols>
void Symbol<Results...>::AddProduction(SymbolSequence<Symbols...> first) {
  AddProduction(first.Action(DefaultAction()));
}

template <class... Results>
template <class Action, class... Symbols>
void Symbol<Results...>::AddProduction(
    std::pair<SymbolSequence<Symbols...>, Action> production) {
  AddProduction(std::unique_ptr<Production<Result>>(
      new ProductionWithAction<Result, Action, Symbols...>(production.first,
                                                           production.second)));
}

template <class Result>
bool ParseTokens(Symbol<Result>* start, const LexerResult& tokens,
                 Result* result) {
  std::unordered_set<Item, base::hash<Item>> table;
  const Item* final_item = RunEarleyAlgorithm(start, tokens, &table);
  if (final_item) {
    *result = start->RunAction(final_item, tokens);
    return true;
  }
  return false;
}

inline bool ParseTokens(Symbol<>* start, const LexerResult& tokens) {
  std::unordered_set<Item, base::hash<Item>> table;
  const Item* final_item = RunEarleyAlgorithm(start, tokens, &table);
  if (final_item) {
    start->RunAction(final_item, tokens);
    return true;
  }
  return false;
}

class Lexer {
 public:
  using InputPosition = std::string::const_iterator;
  using PatternFunction = bool (*)(InputPosition*);

  void SetWhitespace(PatternFunction whitespace) {
    match_whitespace_ = whitespace;
  }

  Symbol<>* Pattern(PatternFunction pattern) { return &patterns_[pattern]; }
  Symbol<>* Token(const std::string& token) { return &keywords_[token]; }
  LexerResult RunLexer(const std::string& input);

 private:
  PatternFunction match_whitespace_;
  std::map<PatternFunction, Symbol<>> patterns_;
  std::map<std::string, Symbol<>> keywords_;

  Symbol<>* MatchToken(InputPosition* pos, const std::string& input);
};

class GrammarBase {
 public:
  using InputPosition = Lexer::InputPosition;
  using PatternFunction = Lexer::PatternFunction;

 private:
  template <class T>
  struct YieldHelper {
    T x;
    T operator()() { return x; }
  };

 protected:
  Symbol<>* Token(const std::string& s) { return lexer_.Token(s); }
  Symbol<>* Pattern(PatternFunction pattern) { return lexer_.Pattern(pattern); }
  void SetWhitespace(PatternFunction ws) { lexer_.SetWhitespace(ws); }

  template <class... Symbols>
  SymbolSequence<Symbols...> Rule(Symbols*... symbols) {
    return SymbolSequence<Symbols...>(symbols...);
  }

  template <class... Ts>
  Symbol<Ts...>* NewSymbol(Symbol<Ts...> s) {
    Symbol<Ts...>* result = new Symbol<Ts...>(std::move(s));
    generated_symbols_.push_back(std::unique_ptr<SymbolBase>(result));
    return result;
  }

  template <class... Ts>
  Symbol<Ts...>* NewSymbol() {
    return NewSymbol(Symbol<Ts...>());
  }

  static bool MatchClass(int (*char_class)(int), InputPosition* pos);
  static bool MatchClass(bool (*char_class)(char), InputPosition* pos);
  static bool MatchString(const char* s, InputPosition* pos);
  static bool MatchAnyChar(InputPosition* pos);

  template <class T>
  YieldHelper<T> Yield(T x) {
    return {std::move(x)};
  }

  struct ExtendVector {
    template <class T>
    std::vector<T> operator()(std::vector<T> x) const {
      return x;
    }
    template <class T, class... Rest>
    std::vector<T> operator()(std::vector<T> v, T x, Rest... rest) const {
      v.push_back(std::move(x));
      return operator()(std::move(v), std::move(rest)...);
    }
  };

  struct MakeVector {
    template <class T, class... Rest>
    std::vector<T> operator()(T x, Rest... rest) const {
      return torque::MakeVector<T>(std::move(x), std::move(rest)...);
    }
  };

  template <class T>
  struct Make {
    template <class... Args>
    T operator()(Args... args) {
      return T{std::move(args)...};
    }
  };

  struct MatchInput {
    std::string operator()() const { return MatchedInput::Get(); }
  };

  template <class T>
  Symbol<std::vector<T>>* NonemptyList(Symbol<T>* element,
                                       Symbol<>* separator) {
    Symbol<std::vector<T>>* list = NewSymbol<std::vector<T>>();
    *list = Symbol<std::vector<T>>{
        Rule(element).Action(MakeVector()),
        Rule(list, separator, element).Action(ExtendVector())};
    return list;
  }

  template <class T>
  Symbol<std::vector<T>>* List(Symbol<T>* element, Symbol<>* separator) {
    return NewSymbol(Symbol<std::vector<T>>{
        Rule(NonemptyList(element, separator)).Action(DefaultAction()),
        Rule().Action(Yield(std::vector<T>()))});
  }

  template <class T, class Result = T>
  Symbol<Result>* TryOrDefault(Symbol<T>* x, Result def = Result()) {
    return NewSymbol(Symbol<Result>{Rule(x), Rule().Action(Yield(def))});
  }

  template <class T>
  Symbol<base::Optional<T>>* Optional(Symbol<T>* x) {
    return TryOrDefault(x, base::Optional<T>());
  }
  Symbol<bool>* Optional(Symbol<>* x) {
    return NewSymbol(
        Symbol<bool>{Rule(x).Action(Yield(true)), Rule().Action(Yield(false))});
  }

  template <class... Symbols>
  InferSymbolType<DefaultAction, Symbols...>* Sequence(Symbols*... args) {
    return NewSymbol(InferSymbolType<DefaultAction, Symbols...>(
        Rule(std::move(args)...).Action(DefaultAction())));
  }

  Lexer& lexer() { return lexer_; }

 private:
  Lexer lexer_;
  std::vector<std::unique_ptr<SymbolBase>> generated_symbols_;
};

template <class... Results>
class Grammar : public GrammarBase {
 public:
  using InputPosition = Lexer::InputPosition;
  using PatternFunction = Lexer::PatternFunction;
  explicit Grammar(Symbol<Results...>* start) : start_(start) {}

  bool Parse(const std::string& input, Results*... results) {
    LexerResult tokens = lexer().RunLexer(input);
    return ParseTokens(start_, tokens, results...);
  }

 private:
  Symbol<Results...>* start_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_EARLEY_PARSER_H_
