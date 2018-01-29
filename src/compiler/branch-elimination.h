// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BRANCH_CONDITION_ELIMINATION_H_
#define V8_COMPILER_BRANCH_CONDITION_ELIMINATION_H_

#include "src/base/compiler-specific.h"
#include "src/compiler/graph-reducer.h"
#include "src/globals.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class CommonOperatorBuilder;
class JSGraph;

template <class A>
class Stack {
 private:
  struct Cons : ZoneObject {
    Cons(A top, Cons* rest) : top(std::move(top)), rest(rest) {}
    A const top;
    Cons* const rest;
  };

 public:
  Stack() : elements_(nullptr), size_(0) {}

  bool operator==(const Stack<A>& other) const {
    if (Size() != other.Size()) return false;
    iterator other_it = other.begin();
    for (iterator it = begin(); it != end(); ++it, ++other_it) {
      if (it == other_it) return true;
      if (*it != *other_it) return false;
    }
    return true;
  }
  bool operator!=(const Stack<A>& other) const { return !(*this == other); }

  const A& Top() const {
    DCHECK_GT(size_, 0);
    return elements_->top;
  }

  Stack Rest() const {
    Stack result = *this;
    result.Pop();
    return result;
  }

  const A& Pop() {
    CHECK_GT(size_, 0);
    const A& top = elements_->top;
    elements_ = elements_->rest;
    --size_;
    return top;
  }

  void Push(A a, Zone* zone) {
    elements_ = new (zone) Cons(std::move(a), elements_);
    ++size_;
  }

  void Push(A a, Zone* zone, const Stack& hint) {
    if (hint.Size() == Size() + 1 && hint.Top() == a && hint.Rest() == *this) {
      *this = hint;
    } else {
      Push(a, zone);
    }
  }

  void ResetToCommonAncestor(Stack other) {
    while (other.Size() > Size()) other.Pop();
    while (other.Size() < Size()) Pop();
    while (elements_ != other.elements_) {
      Pop();
      other.Pop();
    }
  }

  size_t Size() const { return size_; }

  class iterator {
   public:
    explicit iterator(Cons* cur) : cur_(cur) {}

    const A& operator*() const { return cur_->top; }
    iterator& operator++() {
      cur_ = cur_->rest;
      return *this;
    }
    bool operator==(const iterator& other) const {
      return this->cur_ == other.cur_;
    }
    bool operator!=(const iterator& other) const { return !(*this == other); }

   private:
    Cons* cur_;
  };

  iterator begin() const { return iterator(elements_); }
  iterator end() const { return iterator(nullptr); }

 private:
  Cons* elements_;
  size_t size_;
};

class V8_EXPORT_PRIVATE BranchElimination final
    : public NON_EXPORTED_BASE(AdvancedReducer) {
 public:
  BranchElimination(Editor* editor, JSGraph* js_graph, Zone* zone);
  ~BranchElimination() final;

  const char* reducer_name() const override { return "BranchElimination"; }

  Reduction Reduce(Node* node) final;

 private:
  struct BranchCondition {
    Node* condition;
    bool is_true;

    bool operator==(BranchCondition other) const {
      return condition == other.condition && is_true == other.is_true;
    }
    bool operator!=(BranchCondition other) const { return !(*this == other); }
  };

  // Class for tracking information about branch conditions.
  // At the moment it is a linked list of conditions and their values
  // (true or false).
  class ControlPathConditions : public Stack<BranchCondition> {
   public:
    Maybe<bool> LookupCondition(Node* condition) const;
    void AddCondition(Zone* zone, Node* condition, bool is_true,
                      ControlPathConditions hint);

   private:
    using Stack<BranchCondition>::Push;
  };

  Reduction ReduceBranch(Node* node);
  Reduction ReduceDeoptimizeConditional(Node* node);
  Reduction ReduceIf(Node* node, bool is_true_branch);
  Reduction ReduceLoop(Node* node);
  Reduction ReduceMerge(Node* node);
  Reduction ReduceStart(Node* node);
  Reduction ReduceOtherControl(Node* node);

  Reduction TakeConditionsFromFirstControl(Node* node);
  Reduction UpdateConditions(Node* node, ControlPathConditions conditions);
  Reduction UpdateConditions(Node* node, ControlPathConditions prev_conditions,
                             Node* current_condition, bool is_true_branch);

  Node* dead() const { return dead_; }
  Graph* graph() const;
  JSGraph* jsgraph() const { return jsgraph_; }
  CommonOperatorBuilder* common() const;

  JSGraph* const jsgraph_;

  // Maps each control node to the condition information known about the node.
  // If the information is nullptr, then we have not calculated the information
  // yet.
  SparseSidetable<ControlPathConditions> node_conditions_;
  Zone* zone_;
  Node* dead_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BRANCH_CONDITION_ELIMINATION_H_
