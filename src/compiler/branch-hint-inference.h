// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BRANCH_HINT_INFERENCE_H_
#define V8_COMPILER_BRANCH_HINT_INFERENCE_H_

#include "src/compiler/common-operator.h"
#include "src/compiler/node-marker.h"
#include "src/compiler/node.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declare.
class JSGraph;

class V8_EXPORT_PRIVATE BranchHintInference final {
 public:
  BranchHintInference(Zone* zone, Graph* graph, CommonOperatorBuilder* common);
  ~BranchHintInference() = default;

  void Reduce();

 private:
  void ProcessCall(Node* node);
  void VisitNode(Node* node);
  void Enqueue(Node* node);
  void ProcessGraph();

  const double kUnlikelyFrequencyThreshold = 0.01;

  CommonOperatorBuilder* common() { return common_; }

  Graph* const graph_;
  ZoneQueue<Node*> to_visit_;
  NodeMarker<bool> seen_;
  CommonOperatorBuilder* common_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BRANCH_HINT_INFERENCE_H_
