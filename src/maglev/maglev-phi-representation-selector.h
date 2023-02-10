// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_
#define V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_

#include "src/handles/handles-inl.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-graph-builder.h"

namespace v8 {
namespace internal {
namespace maglev {

class Graph;

class MaglevPhiRepresentationSelector {
 public:
  explicit MaglevPhiRepresentationSelector(MaglevGraphBuilder* builder)
      : builder_(builder),
        new_nodes_current_block_start_(builder->zone()),
        new_nodes_current_block_end_(builder->zone()),
        new_nodes_after_other_(builder->zone()) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) { MergeNewNodesInBlock(current_block_); }
  void PreProcessBasicBlock(BasicBlock* block) {
    MergeNewNodesInBlock(current_block_);
    current_block_ = block;
  }

  void Process(Phi* node, const ProcessingState&);

  void Process(JumpLoop* node, const ProcessingState&) {
    FixLoopPhisBackedge(node->target());
  }

  template <class NodeT>
  void Process(NodeT* node, const ProcessingState&) {
    UpdateNodeInputs(node);
  }

 private:
  void ConvertTaggedPhiToInt32(Phi* phi);
  void ConvertTaggedPhiToUint32(Phi* phi);
  void ConvertTaggedPhiToFloat64(Phi* phi);

  template <class NodeT>
  void UpdateNodeInputs(NodeT* n) {
    NodeBase* node = static_cast<NodeBase*>(n);
    for (int i = 0; i < node->input_count(); i++) {
      ValueNode* input = node->input(i).node();
      if (IsUntagging(input->opcode()) && input->input(0).node()->Is<Phi>() &&
          input->input(0).node()->Cast<Phi>()->repr() !=
              PhiRepresentation::kTagged) {
        // We'll remove the conversion, and maybe insert another one instead.
        node->change_input(i, GetInputReplacement(input));
      } else if (Phi* phi = input->TryCast<Phi>()) {
        // If the input is a Phi and it was used without any untagging, then we
        // need to retag it.
        if (!IsUntagging(n->opcode()) &&
            phi->repr() != PhiRepresentation::kTagged) {
          node->change_input(
              i, TagPhi(phi, current_block_, NewNodePosition::kStart));
        }
      }
    }
  }

  void EnsurePhiInputsTagged(Phi* phi);

  bool IsUntagging(Opcode op);
  ValueNode* GetInputReplacement(ValueNode* old_input);

  enum class NewNodePosition { kStart, kEnd, kAfterNode };

  ValueNode* TagPhi(Phi* phi, BasicBlock* block, NewNodePosition pos);

  ValueNode* AddNode(ValueNode* node, BasicBlock* block, NewNodePosition pos,
                     base::Optional<ValueNode*> prev = base::nullopt);

  void MergeNewNodesInBlock(BasicBlock* block);

  // If {block} jumps back to the start of a loop header, FixLoopPhisBackedge
  // inserts the necessary tagging on the backedge of the loop Phis of the loop
  // header.
  void FixLoopPhisBackedge(BasicBlock* block);

  MaglevGraphBuilder* builder_ = nullptr;
  BasicBlock* current_block_ = nullptr;

  ZoneVector<Node*> new_nodes_current_block_start_;
  ZoneVector<Node*> new_nodes_current_block_end_;
  ZoneVector<std::pair<Node*, Node*>> new_nodes_after_other_;
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_
