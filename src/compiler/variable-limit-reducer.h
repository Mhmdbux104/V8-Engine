// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_VARIABLE_LIMIT_REDUCER_H_
#define V8_COMPILER_VARIABLE_LIMIT_REDUCER_H_

#include "src/base/compiler-specific.h"
#include "src/common/globals.h"
#include "src/compiler/functional-list.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/node-aux-data.h"
#include "src/compiler/operation-typer.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class Graph;
class Node;

class V8_EXPORT_PRIVATE VariableLimitReducer final
    : public NON_EXPORTED_BASE(AdvancedReducer) {
 public:
  VariableLimitReducer(Editor* editor, Graph* jsgraph, JSHeapBroker* broker,
                       Zone* zone);
  ~VariableLimitReducer() final;

  const char* reducer_name() const override { return "VariableLimitReducer"; }

  Reduction Reduce(Node* node) final;

 private:
  enum ConstraintKind { kStrict, kNonStrict };

  struct Constraint {
    Node* left;
    ConstraintKind kind;
    Node* right;

    bool operator!=(const Constraint& other) const {
      return left != other.left || kind != other.kind || right != other.right;
    }
  };

  using VariableLimitReducers = FunctionalList<Constraint>;

  Reduction ReduceIf(Node* node, bool polarity);
  Reduction ReduceBranch(Node* node);
  Reduction ReduceLoop(Node* node);
  Reduction ReduceMerge(Node* node);
  Reduction ReduceStart(Node* node);
  Reduction ReduceOtherControl(Node* node);

  Reduction TakeConditionsFromFirstControl(Node* node);
  Reduction UpdateLimits(Node* node, VariableLimitReducers variable_limits);

  void AddCmpToLimits(VariableLimitReducers* limits, Node* node,
                      ConstraintKind kind, bool polarity);

  struct VariableBound {
    double min = -V8_INFINITY;
    double max = V8_INFINITY;
  };
  VariableBound TryVariableLimitOptimizer(Node*, Node*);

  Reduction ReduceNumberLessThan(Node* node);

  Graph* graph() const { return graph_; }
  Graph* const graph_;
  OperationTyper op_typer_;

  Zone* graph_zone();
  Zone* temp_zone() { return temp_zone_; }
  Zone* temp_zone_;

  // Maps each control node to the condition information known about the node.
  // If the information is nullptr, then we have not calculated the information
  // yet.
  NodeAuxData<VariableLimitReducers> limits_;
  NodeAuxData<bool> reduced_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_VARIABLE_LIMIT_REDUCER_H_
