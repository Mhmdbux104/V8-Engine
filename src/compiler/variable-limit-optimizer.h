// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_VARIABLE_LIMIT_OPTIMIZER_H_
#define V8_COMPILER_VARIABLE_LIMIT_OPTIMIZER_H_

#include "src/compiler/functional-list.h"
#include "src/compiler/node-aux-data.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace compiler {

class CommonOperatorBuilder;
class Graph;
class Node;

enum ConstraintKind { kStrict, kNonStrict };

struct Constraint {
  Node* left;
  ConstraintKind kind;
  Node* right;

  bool operator!=(const Constraint& other) const {
    return left != other.left || kind != other.kind || right != other.right;
  }
};

using VariableLimits = FunctionalList<Constraint>;

class VariableLimitOptimizer {
 public:
  void Run();

  VariableLimitOptimizer(Graph* graph, CommonOperatorBuilder* common,
                         Zone* zone);

  VariableLimits getLimitsForNode(Node* node) { return limits_.Get(node); }

 private:
  const int kAssumedLoopEntryIndex = 0;
  const int kFirstBackedge = 1;

  void VisitNode(Node* node);
  void VisitMerge(Node* node);
  void VisitIf(Node* node, bool polarity);
  void VisitStart(Node* node);
  void VisitLoopExit(Node* node);
  void VisitOtherControl(Node* node);

  void AddCmpToLimits(VariableLimits* limits, Node* node, ConstraintKind kind,
                      bool polarity);

  void TakeConditionsFromFirstControl(Node* node);

  Graph* graph() { return graph_; }
  CommonOperatorBuilder* common() { return common_; }
  Zone* zone() { return zone_; }

  Graph* graph_;
  CommonOperatorBuilder* common_;
  Zone* zone_;
  NodeAuxData<VariableLimits> limits_;
  NodeAuxData<bool> reduced_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_VARIABLE_LIMIT_OPTIMIZER_H_
