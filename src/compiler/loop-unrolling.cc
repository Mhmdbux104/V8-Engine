// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/loop-unrolling.h"

#include "src/base/small-vector.h"
#include "src/codegen/tick-counter.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/loop-analysis.h"

namespace v8 {
namespace internal {
namespace compiler {

void LoopUnroller::Unroll() {
  for (const LoopTree::Loop* loop : loop_tree_->inner_loops()) UnrollLoop(loop);
}

void LoopUnroller::UnrollLoop(const LoopTree::Loop* loop) {
  Node* loop_node = loop_tree_->GetLoopControl(loop);

  // No back-jump to the loop header means this is not really a loop.
  if (loop_node->InputCount() < 2) return;

  {
    bool found_marked_exit = false;
    for (Node* use : loop_node->uses()) {
      if (use->opcode() == IrOpcode::kLoopExit) {
        found_marked_exit = true;
        break;
      }
    }
    if (!found_marked_exit) return;  // Not a loop we want to unroll.
  }

  size_t copied_size = loop->TotalSize() * 2;
  NodeVector pairs(tmp_zone_);
  NodeCopier copier(graph_, copied_size, &pairs);

  // Copy all the nodes of loop. The copies will become the second loop
  // iteration.
  copier.CopyNodes(graph_, tmp_zone_, graph_->NewNode(common_->Dead()),
                   loop_tree_->LoopNodes(loop), source_positions_,
                   node_origins_);

  Node* loop_node_copy = copier.map(loop_node);

  // Replace loop exits with merges from both iterations.
  // Remove stack check of the second iteration.
  for (Node* node : loop_tree_->LoopNodes(loop)) {
    switch (node->opcode()) {
      case IrOpcode::kBranch:
        if (node->InputAt(0)->opcode() == IrOpcode::kStackPointerGreaterThan) {
          // Remove stack check for the second iteration by replacing its
          // condition with {true}. Dead code elimination will clean up the
          // unreachable nodes later.
          copier.map(node)->ReplaceInput(
              0, graph_->NewNode(common_->Int32Constant(1)));
        }
        break;

      case IrOpcode::kLoopExit:
        if (node->InputAt(1) == loop_node) {
          // Create a merge from both loop iterations.
          Node* merge_node =
              graph_->NewNode(common_->Merge(2), node, copier.map(node));
          for (Edge use_edge : node->use_edges()) {
            Node* use = use_edge.from();
            if (loop_tree_->Contains(loop, use)) {
              const Operator* phi_operator;
              if (use->opcode() == IrOpcode::kLoopExitEffect) {
                phi_operator = common_->EffectPhi(2);
              } else {
                DCHECK(use->opcode() == IrOpcode::kLoopExitValue);
                phi_operator =
                    common_->Phi(LoopExitValueRepresentationOf(use->op()), 2);
              }
              Node* phi = graph_->NewNode(phi_operator, use, copier.map(use),
                                          merge_node);
              use->ReplaceUses(phi);
              // Repair phi which we just broke.
              phi->ReplaceInput(0, use);
            } else if (use != merge_node) {
              use->ReplaceInput(use_edge.index(), merge_node);
            }
          }
        }
        break;

      default:
        break;
    }
  }

  // Rewire the two iterations of the loop. The first iteration should flow into
  // the second one instead of itself. The second should flow into the first
  // instead of itself.

  // 1) Rewire control.
  for (int i = 1; i < loop_node->InputCount(); i++) {
    DCHECK(loop_node->InputAt(i) != loop_node_copy->InputAt(i));
    Node* first_iteration_input = loop_node->InputAt(i);
    loop_node->ReplaceInput(i, loop_node_copy->InputAt(i));
    loop_node_copy->ReplaceInput(i, first_iteration_input);
  }
  loop_node_copy->RemoveInput(0);
  NodeProperties::ChangeOp(loop_node_copy,
                           common_->Merge(loop_node->InputCount() - 1));

  // 2) Rewire phis and loop exits.
  for (Node* use : loop_node->uses()) {
    if (NodeProperties::IsPhi(use)) {
      int count = use->opcode() == IrOpcode::kPhi
                      ? use->op()->ValueInputCount()
                      : use->op()->EffectInputCount();
      // Phis depending on the loop header in the first and second iteration
      // should exchange inputs.
      for (int i = 1; i < count; i++) {
        // DCHECK(use->InputAt(i) != copier.map(use)->InputAt(i));
        Node* first_iteration_input = use->InputAt(i);
        use->ReplaceInput(i, copier.map(use)->InputAt(i));
        copier.map(use)->ReplaceInput(i, first_iteration_input);
      }

      // The second iteration phis should not depend on the non-recursive input
      // of the loop. Remove their first input.
      copier.map(use)->RemoveInput(0);
      NodeProperties::ChangeOp(copier.map(use),
                               common_->ResizeMergeOrPhi(use->op(), count - 1));
    }

    // Exits should now point to the loop header.
    if (use->opcode() == IrOpcode::kLoopExit) {
      copier.map(use)->ReplaceInput(1, loop_node);
    }
  }
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
