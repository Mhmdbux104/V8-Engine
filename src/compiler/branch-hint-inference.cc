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

BranchHintInference::BranchHintInference(Zone* zone, Graph* graph,
                                         CommonOperatorBuilder* common)
    : graph_(graph), to_visit_(zone), seen_(graph, 3), common_(common) {}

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
    // If a function call has a low frequency, we mark its control as unlikely,
    // and it is has a high frequency, we mark it as likely. If the code only
    // contains patterns like:
    //
    //    if (cond) {
    //       f(x); // high frequency
    //    } else {
    //       g(x); // low frequency
    //    }
    //
    // Then there is some redundancy (meaning, only updating hints of function
    // calls with low frequency would be enough). However, this is necessary to
    // handle cases where only one side of the branch has a function call (which
    // has either a high or a low frequency). For instance:
    //
    //    if (cond) {
    //        f(x); // high or low frequency
    //    } else {
    //        x = y * 42;
    //        ...   // some instructions without function call
    //    }
    //
    // In this case, if `f` has a high (resp. low) frequency, then we'd like to
    // defer the other side (resp. its side) of the conditional.
    //
    // Note that it's imortant to first check <= before >= because it's possible
    // that max_frequency_ is 0, which would mean that no function calls are
    // ever actually done (including this one), which means that this path is
    // basically never taken, and we thus want to defer this block. In this
    // case, both the "if" and "else if" tests are true (<= and >=), so we check
    // <= first to defer the current block in that case.
    if (frequency.value() <= max_frequency_ * kDeferFrequencyThreshold) {
      NodeProperties::MarkControlDeferred(NodeProperties::GetControlInput(node),
                                          common());
    } else if (frequency.value() >=
               max_frequency_ - max_frequency_ * kDeferFrequencyThreshold) {
      NodeProperties::MarkControlNotDeferred(
          NodeProperties::GetControlInput(node), common());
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
