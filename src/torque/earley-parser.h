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
               std::string::const_iterator end, SourcePosition pos)
      : begin(begin), end(end), pos(pos) {}
  std::string::const_iterator begin;
  std::string::const_iterator end;
  SourcePosition pos;
  std::string ToString() const { return {begin, end}; }
};

struct LexerResult {
  std::vector<Symbol<>*> token_symbols;
  std::vector<MatchedInput> token_contents;
};

// The right-hand side of a rule, which is a list of symbols.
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

// A Symbol represents a terminal or a non-terminal of the grammar.
// It stores a list of productions, which form the rules with this symbol as the
// left-hand side.
// Terminals have an empty list of productions, they are created by the Lexer
// instead.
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

// Items are the core datastructure of Earley's algorithm.
// They consist of a (partially) matched rule (consisting of a left-hand side
// and a right-hand side), a marked position inside of the right-hand side of
// the rule (traditionally written as a dot) and an input range from {start} to
// {pos} that matches the symbols of the right-hand side that are left of the
// mark. In addition, they store a child and a left-sibling pointer to
// reconstruct the AST in the end.
class Item {
 public:
  Item(SymbolBase* left, const ProductionBase* right, size_t mark, size_t start,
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
  SymbolBase* NextSymbol() const {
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

  SymbolBase* left() const { return left_; }
  const ProductionBase* right() const { return right_; }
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

// Map <T> to T and <> to void.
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
// A Symbol has a list of right-hand sides (we called productions), which
// together with the symbol form a set of rules of the grammar.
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
    return static_cast<const Production<Result>*>(item->right())
        ->RunAction(item, tokens);
  }

 private:
  Production<Result>* production(size_t index) {
    return static_cast<Production<Result>*>(SymbolBase::production(index));
  }
};

// type_list is a dummy struct to store a list of types.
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

// Accumulate all results of a list of Symbol<...> types.
// For example, Symbol<A>, Symbol<>, Symbol<B> are mapped to type_list<A,B>.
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

// Compute the result type of calling a function object of type Action with
// arguments of types Results...
template <class Action, class Results>
struct action_result_type {};
template <class Action, class... Results>
struct action_result_type<Action, type_list<Results...>> {
  using type = decltype(std::declval<Action>()(std::declval<Results>()...));
};
template <class Action>
struct action_result_type<Action, SuppressCompileErrors> {
  using type = SuppressCompileErrors;
};

template <class Action, class... Symbols>
using InferProductionResultType = typename action_result_type<
    Action, typename accumulate_symbol_results<Symbols...>::type>::type;

template <class Action, class... Symbols>
using InferSymbolType = typename std::conditional<
    std::is_same<void, InferProductionResultType<Action, Symbols...>>::value,
    Symbol<>, Symbol<InferProductionResultType<Action, Symbols...>>>::type;

// The default action associated with a production accumulates all results of a
// production, using std::pair or std::tuple if there are multiple results.
struct DefaultAction {
  void operator()() const {}
  template <class T>
  T operator()(T x) const {
    return x;
  }
  template <class T1, class T2>
  std::pair<T1, T2> operator()(T1 x1, T2 x2) const {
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

  // Attach an action to a sequence of symbols, which is used to construct a
  // {ProductionWithAction}.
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
                           const LexerResult& tokens) const = 0;

  explicit Production(std::vector<SymbolBase*> sequence)
      : ProductionBase(sequence) {}
};

// This is a temporary helper class to iterate over {children} while using a
// {type_list} as a dummy argument to know the result type of each child.
// At the same time, the results of calling RunAction on the children are
// collected as additional arguments to IterateChildren().
template <class Action, class Result>
struct RecurseOnChildren {
  const Item* parent;
  const std::vector<const Item*>& children;
  const Action& action;
  const LexerResult& tokens;

  // Base case: Run action using all the collected results.
  template <class... CollectedResults>
  Result IterateChildren(size_t child_index, type_list<>,
                         CollectedResults... collected_results) {
    DCHECK_EQ(children.size(), child_index);
    MatchedInput::Scope matched_scope(parent->GetMatchedInput(tokens));
    CurrentSourcePosition::Scope pos_scope(MatchedInput::Get().pos);
    return action(std::move(collected_results)...);
  }

  // Child has no result: Run the action but don't use the result.
  template <class... Symbols, class... CollectedResults>
  Result IterateChildren(size_t child_index, type_list<Symbol<>, Symbols...>,
                         CollectedResults... collected_results) {
    if (const Item* child = children[child_index]) {
      Symbol<>* symbol = static_cast<Symbol<>*>(child->left());
      symbol->RunAction(child, tokens);
    }
    return IterateChildren(child_index + 1, type_list<Symbols...>(),
                           std::move(collected_results)...);
  }

  // Recursive case: Run action for child and collect result as an argument to
  //                 the recursive call of IterateChildren.
  template <class T, class... Symbols, class... CollectedResults>
  Result IterateChildren(size_t child_index, type_list<Symbol<T>, Symbols...>,
                         CollectedResults... collected_results) {
    const Item* child = children[child_index];
    Symbol<T>* symbol = static_cast<Symbol<T>*>(child->left());
    return IterateChildren(child_index + 1, type_list<Symbols...>(),
                           std::move(collected_results)...,
                           symbol->RunAction(child, tokens));
  }
};

// A production with an associated action to be run when parsing has finished.
template <class Result, class Action, class... Symbols>
class ProductionWithAction : public Production<Result> {
 public:
  using InferredResult = InferProductionResultType<Action, Symbols...>;
  ProductionWithAction(SymbolSequence<Symbols...> symbols, Action action)
      : Production<Result>(symbols.UntypedSymbols()), action_(action) {}

 private:
  Action action_;

  Result RunAction(const Item* completed_item,
                   const LexerResult& tokens) const override {
    // Avoid lengthy compile errors by using a dummy implementation if no or a
    // wrong result was inferred.
    return RunActionInternal(
        completed_item, tokens, std::integral_constant < bool,
        std::is_convertible<InferredResult, Result>::value &&
            !std::is_same<InferredResult, SuppressCompileErrors>::value > ());
  }

  Result RunActionInternal(const Item* completed_item,
                           const LexerResult& tokens, std::true_type) const {
    std::vector<const Item*> children = completed_item->Children();
    return RecurseOnChildren<Action, Result>{completed_item, children, action_,
                                             tokens}
        .IterateChildren(0, type_list<Symbols...>());
  }

  Result RunActionInternal(const Item* completed_item,
                           const LexerResult& tokens, std::false_type) const {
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
    std::pair<SymbolSequence<Symbols...>, Action> pair) {
  AddProduction(std::unique_ptr<Production<Result>>(
      new ProductionWithAction<Result, Action, Symbols...>(pair.first,
                                                           pair.second)));
}

template <class Result>
void ParseTokens(Symbol<Result>* start, const LexerResult& tokens,
                 Result* result) {
  std::unordered_set<Item, base::hash<Item>> table;
  const Item* final_item = RunEarleyAlgorithm(start, tokens, &table);
  *result = start->RunAction(final_item, tokens);
}

inline void ParseTokens(Symbol<>* start, const LexerResult& tokens) {
  std::unordered_set<Item, base::hash<Item>> table;
  const Item* final_item = RunEarleyAlgorithm(start, tokens, &table);
  start->RunAction(final_item, tokens);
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

  Symbol<>* Pattern(PatternFunction pattern) { return &patterns_[pattern]; }
  Symbol<>* Token(const std::string& keyword) { return &keywords_[keyword]; }
  LexerResult RunLexer(const std::string& input);

 private:
  PatternFunction match_whitespace_ = [](InputPosition*) { return false; };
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
    T operator()() const { return x; }
  };

 protected:
  Symbol<>* Token(const std::string& s) { return lexer_.Token(s); }
  Symbol<>* Pattern(PatternFunction pattern) { return lexer_.Pattern(pattern); }
  void SetWhitespace(PatternFunction ws) { lexer_.SetWhitespace(ws); }

  template <class... Symbols>
  SymbolSequence<Symbols...> Rule(Symbols*... symbols) {
    return SymbolSequence<Symbols...>(symbols...);
  }

  // NewSymbol() allocates a fresh symbol and stores it in the current grammar.
  // This is necessary to define helpers that create new symbols.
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

  // Helper functions to define lexer patterns. If they match, they return true
  // and advance {pos}. Otherwise, {pos} is unchanged.
  static bool MatchChar(int (*char_class)(int), InputPosition* pos);
  static bool MatchChar(bool (*char_class)(char), InputPosition* pos);
  static bool MatchAnyChar(InputPosition* pos);
  static bool MatchString(const char* s, InputPosition* pos);

  // The action Yield(x) always produces (a copy of) x as a result.
  template <class T>
  YieldHelper<T> Yield(T x) {
    return {std::move(x)};
  }

  // The action Make<T>() constructs a T using the results of the production as
  // constructor arguments.
  template <class T>
  struct Make {
    template <class... Args>
    T operator()(Args... args) const {
      return T{std::move(args)...};
    }
  };

  // The action MatchInput() always produces the input matched by the production
  // as result.
  struct MatchInput {
    std::string operator()() const { return MatchedInput::Get().ToString(); }
  };

  // Create a new symbol to parse the given sequence of symbols.
  template <class... Symbols>
  InferSymbolType<DefaultAction, Symbols...>* Sequence(Symbols*... args) {
    return NewSymbol(InferSymbolType<DefaultAction, Symbols...>(
        Rule(std::move(args)...).Action(DefaultAction())));
  }

  // Try to parse {s} and return the result. Otherwise, the result is {def}.
  template <class T, class Result = T>
  Symbol<Result>* TryOrDefault(Symbol<T>* s, Result def = Result()) {
    return NewSymbol(Symbol<Result>{Rule(s), Rule().Action(Yield(def))});
  }

  // For example, NonemptyList(Token("A"), Token(",")) parses any of
  // A or A,A or A,A,A and so on.
  template <class T>
  Symbol<std::vector<T>>* NonemptyList(Symbol<T>* element,
                                       Symbol<>* separator) {
    Symbol<std::vector<T>>* list = NewSymbol<std::vector<T>>();
    *list = Symbol<std::vector<T>>{
        Rule(element).Action([](T x) {
          std::vector<T> result;
          result.push_back(std::move(x));
          return result;
        }),
        Rule(list, separator, element).Action([](std::vector<T> l, T x) {
          l.push_back(std::move(x));
          return l;
        })};
    return list;
  }

  template <class T>
  Symbol<std::vector<T>>* List(Symbol<T>* element, Symbol<>* separator) {
    return TryOrDefault(NonemptyList(element, separator), std::vector<T>());
  }

  template <class T>
  Symbol<base::Optional<T>>* Optional(Symbol<T>* x) {
    return TryOrDefault(x, base::Optional<T>());
  }
  Symbol<bool>* Optional(Symbol<>* x) {
    return NewSymbol(
        Symbol<bool>{Rule(x).Action(Yield(true)), Rule().Action(Yield(false))});
  }

  Lexer& lexer() { return lexer_; }

 private:
  Lexer lexer_;
  std::vector<std::unique_ptr<SymbolBase>> generated_symbols_;
};

// A grammar can have one or zero results, which are the results of the start
// symbol.
// Grammar is intended to be subclassed, with Symbol<...> members forming the
// mutually recursive rules of the grammar.
template <class... Results>
class Grammar : public GrammarBase {
 public:
  using InputPosition = Lexer::InputPosition;
  explicit Grammar(Symbol<Results...>* start) : start_(start) {}

  void Parse(const std::string& input, Results*... results) {
    LexerResult tokens = lexer().RunLexer(input);
    ParseTokens(start_, tokens, results...);
  }

 private:
  Symbol<Results...>* start_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_EARLEY_PARSER_H_
