// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/branch-hint-inference.h"

#include "src/compiler/graph.h"
#include "src/compiler/js-heap-broker.h"
#include "src/compiler/js-operator.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/opcodes.h"
#include "src/compiler/raw-machine-assembler.h"

namespace v8 {
namespace internal {
namespace compiler {

BranchHintInference::BranchHintInference(Zone* zone, Graph* graph)
    : graph_(graph), to_visit_(zone), seen_(graph, 3), common_(zone) {}

void BranchHintInference::ProcessCall(Node* node) {
  DCHECK(node->opcode() == IrOpcode::kJSCall ||
         node->opcode() == IrOpcode::kJSConstruct);

  CallFrequency frequency;
  if (node->opcode() == IrOpcode::kJSCall) {
    CallParameters const p = CallParametersOf(node->op());
    frequency = p.frequency();
  } else {
    ConstructParameters const p = ConstructParametersOf(node->op());
    frequency = p.frequency();
  }

  if (!frequency.IsKnown()) return;

  if (current_phase_ == Phase::kCollect) {
    max_frequency_ = std::fmax(frequency.value(), max_frequency_);
  } else {
    DCHECK_EQ(current_phase_, Phase::kDefer);
    if (frequency.value() <= max_frequency_ * kDeferFrequencyThreshold) {
      NodeProperties::MarkControlDeferred(NodeProperties::GetControlInput(node),
                                          common());
    }
  }
}

void BranchHintInference::VisitNode(Node* node) {
  if (node->opcode() == IrOpcode::kJSCall ||
      node->opcode() == IrOpcode::kJSConstruct) {
    ProcessCall(node);
  }

  for (Node* input : node->inputs()) {
    Enqueue(input);
  }
}

void BranchHintInference::Enqueue(Node* node) {
  if (SeenInPhase(node)) return;
  SetSeenInPhase(node);
  to_visit_.push(node);
}

void BranchHintInference::ProcessGraph() {
  Enqueue(graph_->end());
  while (!to_visit_.empty()) {
    Node* node = to_visit_.front();
    to_visit_.pop();
    VisitNode(node);
  }
}

void BranchHintInference::Reduce() {
  // Finding the max frequency
  current_phase_ = Phase::kCollect;
  ProcessGraph();

  // Marking as defered blocks with function calls with low frequency
  current_phase_ = Phase::kDefer;
  ProcessGraph();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
