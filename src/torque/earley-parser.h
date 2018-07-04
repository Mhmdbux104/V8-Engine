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

class SymbolBase;

template <class Result>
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
  std::vector<Symbol<void>*> token_symbols;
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

template <class Result>
class Production : public ProductionBase {
 public:
  virtual Result RunAction(const Item* completed_item,
                           const LexerResult& tokens) const = 0;

  explicit Production(std::vector<SymbolBase*> sequence)
      : ProductionBase(sequence) {}
};

template <class... Results>
class SymbolSequence {
 public:
  explicit SymbolSequence(Symbol<Results>*... symbols) : symbols_{symbols...} {}

  const std::vector<SymbolBase*>& UntypedSymbols() const { return symbols_; }

  // Attach an action to a sequence of symbols, which is used to construct a
  // {ProductionWithAction}.
  template <class F>
  std::pair<SymbolSequence, F> WithAction(F f) const {
    return {*this, std::move(f)};
  }

 private:
  std::vector<SymbolBase*> symbols_;
};

// A Symbol is a terminal or non-terminal of the context free Grammar.
// A Symbol has a list of right-hand sides (we called productions), which
// together with the symbol form a set of rules of the grammar.
// Each production can have an action attached to it, which is executed after
// the parsing is finished. All productions of a symbol must have actions with
// the same return type.
// Symbols need to reside at stable memory addresses, because the addresses are
// used in the parser.
template <class Result>
class Symbol : public SymbolBase {
 public:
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
  template <class... ChildResults, class Action>
  void AddProduction(
      std::pair<SymbolSequence<ChildResults...>, Action> production);
  template <class... ChildResults>
  void AddProduction(SymbolSequence<ChildResults...> seq);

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

template <class... Ts>
struct Tuple {};
template <class Head, class... Tail>
struct Tuple<Head, Tail...> {
  Head head;
  Tuple<Tail...> tail;
};

template <class Result>
struct TypedItem {
  const Item* item;
  Symbol<Result>* symbol() const {
    return static_cast<Symbol<Result>*>(item->left());
  }
};

template <size_t start, class FirstResult, class... ChildResults>
Tuple<TypedItem<FirstResult>, TypedItem<ChildResults>...> TypeChildren(
    const std::vector<const Item*>& children) {
  DCHECK_LT(start, children.size());
  return {TypedItem<FirstResult>{children[start]},
          TypeChildren<start + 1, ChildResults...>(children)};
}
template <size_t start>
Tuple<> TypeChildren(const std::vector<const Item*>& children) {
  DCHECK_EQ(start, children.size());
  return {};
}

// This is a temporary helper class to iterate over {children} while using a
// {type_list} as a dummy argument to know the result type of each child.
// At the same time, the results of calling RunAction on the children are
// collected as additional arguments to IterateChildren().
template <class Action, class Result>
struct RecurseOnChildren {
 public:
  const Item* parent;
  const Action& action;
  const LexerResult& tokens;

  template <class... ChildResults>
  Result IterateChildren(const Tuple<TypedItem<ChildResults>...>& children) {
    return IterateChildrenRecursive(children);
  }

 private:
  // Base case: Run action using all the collected results.
  template <class... CollectedResults>
  Result IterateChildrenRecursive(const Tuple<>& children,
                                  CollectedResults... collected_results) {
    MatchedInput::Scope matched_scope(parent->GetMatchedInput(tokens));
    CurrentSourcePosition::Scope pos_scope(MatchedInput::Get().pos);
    return action(std::move(collected_results)...);
  }

  // Child has no result: Run the action but don't use the result.
  template <class... ChildResults, class... CollectedResults>
  Result IterateChildrenRecursive(
      const Tuple<TypedItem<void>, TypedItem<ChildResults>...>& children,
      CollectedResults... collected_results) {
    if (children.head.item)
      children.head.symbol()->RunAction(children.head.item, tokens);
    return IterateChildrenRecursive(children.tail,
                                    std::move(collected_results)...);
  }

  // Recursive case: Run action for child and collect result as an argument to
  //                 the recursive call of IterateChildren.
  template <
      class FirstResult, class... ChildResults, class... CollectedResults,
      class = typename std::enable_if<!std::is_void<FirstResult>::value>::type>
  Result IterateChildrenRecursive(
      const Tuple<TypedItem<FirstResult>, TypedItem<ChildResults>...>& children,
      CollectedResults... collected_results) {
    return IterateChildrenRecursive(
        children.tail, std::move(collected_results)...,
        children.head.symbol()->RunAction(children.head.item, tokens));
  }
};

// A production with an associated action to be run when parsing has finished.
template <class Result, class Action, class... ChildResults>
class ProductionWithAction : public Production<Result> {
 public:
  ProductionWithAction(SymbolSequence<ChildResults...> symbols, Action action)
      : Production<Result>(symbols.UntypedSymbols()), action_(action) {}

 private:
  Action action_;

  Result RunAction(const Item* completed_item,
                   const LexerResult& tokens) const override {
    return RecurseOnChildren<Action, Result>{completed_item, action_, tokens}
        .IterateChildren(TypeChildren<size_t{0}, ChildResults...>(
            completed_item->Children()));
  }
};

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

template <class Result>
template <class... ChildResults>
void Symbol<Result>::AddProduction(SymbolSequence<ChildResults...> first) {
  AddProduction(first.WithAction(DefaultAction()));
}

template <class Result>
template <class... ChildResults, class Action>
void Symbol<Result>::AddProduction(
    std::pair<SymbolSequence<ChildResults...>, Action> pair) {
  AddProduction(std::unique_ptr<Production<Result>>(
      new ProductionWithAction<Result, Action, ChildResults...>(pair.first,
                                                                pair.second)));
}

template <class Result>
Result ParseTokens(Symbol<Result>* start, const LexerResult& tokens) {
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

  Symbol<void>* Pattern(PatternFunction pattern) { return &patterns_[pattern]; }
  Symbol<void>* Token(const std::string& keyword) {
    return &keywords_[keyword];
  }
  LexerResult RunLexer(const std::string& input);

 private:
  PatternFunction match_whitespace_ = [](InputPosition*) { return false; };
  std::map<PatternFunction, Symbol<void>> patterns_;
  std::map<std::string, Symbol<void>> keywords_;
  Symbol<void>* MatchToken(InputPosition* pos, const std::string& input);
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
  Symbol<void>* Token(const std::string& s) { return lexer_.Token(s); }
  Symbol<void>* Pattern(PatternFunction pattern) {
    return lexer_.Pattern(pattern);
  }
  void SetWhitespace(PatternFunction ws) { lexer_.SetWhitespace(ws); }

  template <class... ChildResults>
  SymbolSequence<ChildResults...> Rule(Symbol<ChildResults>*... symbols) {
    return SymbolSequence<ChildResults...>(symbols...);
  }

  // NewSymbol() allocates a fresh symbol and stores it in the current grammar.
  // This is necessary to define helpers that create new symbols.
  template <class Result>
  Symbol<Result>* NewSymbol(Symbol<Result> s) {
    Symbol<Result>* result = new Symbol<Result>(std::move(s));
    generated_symbols_.push_back(std::unique_ptr<SymbolBase>(result));
    return result;
  }
  template <class Result>
  Symbol<Result>* NewSymbol() {
    return NewSymbol(Symbol<Result>());
  }

  // Helper functions to define lexer patterns. If they match, they return true
  // and advance {pos}. Otherwise, {pos} is unchanged.
  static bool MatchChar(int (*char_class)(int), InputPosition* pos);
  static bool MatchChar(bool (*char_class)(char), InputPosition* pos);
  static bool MatchAnyChar(InputPosition* pos);
  static bool MatchString(const char* s, InputPosition* pos);

  // The action Yield(x) always produces (a copy of) {x} as a result.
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

  // The action MatchInput() produces the input matched by the production as
  // result.
  struct MatchInput {
    std::string operator()() const { return MatchedInput::Get().ToString(); }
  };

  // Create a new symbol to parse the given sequence of symbols.
  template <class Result, class... ChildResults>
  Symbol<Result>* Sequence(Symbol<ChildResults>*... symbols) {
    return NewSymbol(Symbol<Result>(
        Rule(std::move(symbols)...).WithAction(DefaultAction())));
  }

  // Try to parse {s} and return the result. Otherwise, the result is {def}.
  template <class T, class Result = T>
  Symbol<Result>* TryOrDefault(Symbol<T>* s, Result def = Result()) {
    return NewSymbol(Symbol<Result>{Rule(s), Rule().WithAction(Yield(def))});
  }

  // For example, NonemptyList(Token("A"), Token(",")) parses any of
  // A or A,A or A,A,A and so on.
  template <class T>
  Symbol<std::vector<T>>* NonemptyList(
      Symbol<T>* element, base::Optional<Symbol<void>*> separator = {}) {
    auto SingletonVector = [](T x) {
      std::vector<T> result;
      result.push_back(std::move(x));
      return result;
    };
    auto AppendVector = [](std::vector<T> l, T x) {
      l.push_back(std::move(x));
      return l;
    };
    Symbol<std::vector<T>>* list = NewSymbol<std::vector<T>>();
    if (separator) {
      *list = Symbol<std::vector<T>>{
          Rule(element).WithAction(SingletonVector),
          Rule(list, *separator, element).WithAction(AppendVector)};
    } else {
      *list =
          Symbol<std::vector<T>>{Rule(element).WithAction(SingletonVector),
                                 Rule(list, element).WithAction(AppendVector)};
    }
    return list;
  }

  template <class T>
  Symbol<std::vector<T>>* List(Symbol<T>* element,
                               base::Optional<Symbol<void>*> separator = {}) {
    return TryOrDefault(NonemptyList(element, separator), std::vector<T>());
  }

  template <class T>
  Symbol<base::Optional<T>>* Optional(Symbol<T>* x) {
    return TryOrDefault(x, base::Optional<T>());
  }
  Symbol<bool>* Optional(Symbol<void>* x) {
    return NewSymbol(Symbol<bool>{Rule(x).WithAction(Yield(true)),
                                  Rule().WithAction(Yield(false))});
  }

  Lexer& lexer() { return lexer_; }

 private:
  Lexer lexer_;
  std::vector<std::unique_ptr<SymbolBase>> generated_symbols_;
};

// A grammar can have a result, which is the results of the start symbol.
// Grammar is intended to be subclassed, with Symbol<...> members forming the
// mutually recursive rules of the grammar.
template <class Result>
class Grammar : public GrammarBase {
 public:
  using InputPosition = Lexer::InputPosition;
  explicit Grammar(Symbol<Result>* start) : start_(start) {}

  Result Parse(const std::string& input) {
    LexerResult tokens = lexer().RunLexer(input);
    ParseTokens(start_, tokens);
  }

 private:
  Symbol<Result>* start_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_EARLEY_PARSER_H_
