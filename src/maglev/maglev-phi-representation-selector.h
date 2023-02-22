// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_
#define V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_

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
        required_conversions_(builder->zone()) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {
    MergeNewNodesInBlock(current_block_);
    FixRequiredConversions();
  }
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
  // Update the inputs of {phi} so that they all have {repr} representation, and
  // updates {phi}'s representation to {repr}.
  void ConvertTaggedPhiTo(Phi* phi, ValueRepresentation repr);

  // Since this pass changes the representation of Phis, it makes some untagging
  // operations outdated: if we've decided that a Phi should have Int32
  // representation, then we don't need to do a kCheckedSmiUntag before using
  // it. UpdateNodeInputs(n) removes such untagging from {n}'s input (and insert
  // new conversions if needed, from Int32 to Float64 for instance).
  template <class NodeT>
  void UpdateNodeInputs(NodeT* n) {
    NodeBase* node = static_cast<NodeBase*>(n);

    if (IsUntagging(NodeBase::opcode_of<NodeT>) &&
        node->input(0).node()->Is<Phi>() &&
        node->input(0).node()->value_representation() !=
            ValueRepresentation::kTagged) {
      // This node is an untagging of a Phi that was untagged. We don't update
      // its input, because retagging the Phi would defeat the purpose of phi
      // untagging. Users of this node will take care of changing it based on
      // the Phi new representation. However, if this untagging is unused, then
      // we need to kill it, because 1) it's unused and 2) its input it untagged
      // even though the node expects it to be tagged. However, because we don't
      // have uses yet, we always kill {node}, and we'll let the users revive it
      // if they need it.
      node->kill();
      if constexpr (std::is_same_v<NodeT, CheckedSmiUntag>) {
        // CheckedSmiUntag for untagged Float64 phi is an exception because it's
        // sometimes used for truncations. For instance, consider:
        //    phi = x || 0;
        //    return phi | 0;
        // Where `x` is a Float64, but which was always 0.0 during feedback
        // collection. Then, `phi` was always a Smi during feedback collection,
        // and the graph builder will insert a CheckedSmiUntag for `phi | 0`.
        // However, given that `x` is a Float64, `phi` will be untagged to
        // Float64 representation, and it could actually be something else than
        // an int, which `phi | 0` should have truncated. In that case, a
        // CheckedSmiUntag without uses should instead become a
        // CheckedTruncateFloat64ToInt32, which will deopt if the Float64 cannot
        // be converted to a Int32 without loosing precision.
        if (node->input(0).node()->value_representation() ==
            ValueRepresentation::kFloat64) {
          required_conversions_.push_back(n);
        }
      }
    }

    for (int i = 0; i < node->input_count(); i++) {
      ValueNode* input = node->input(i).node();
      if (IsUntagging(input->opcode()) && input->input(0).node()->Is<Phi>() &&
          input->input(0).node()->value_representation() !=
              ValueRepresentation::kTagged) {
        // Note that we're using `IsUntagging(opcode)` rather than
        // `input->properties().is_conversion` because truncations also need to
        // be updated, and they don't have the is_conversion property.
        node->change_input(i, GetInputReplacement(input));
      } else if (Phi* phi = input->TryCast<Phi>()) {
        // If the input is a Phi and it was used without any untagging, then we
        // need to retag it.
        if (!IsUntagging(n->opcode()) &&
            phi->value_representation() != ValueRepresentation::kTagged) {
          // If {n} is a conversion that isn't an untagging, then it has to have
          // been inserted during this phase, because it knows that {phi} isn't
          // tagged. As such, we don't do anything in that case.
          if (!n->properties().is_conversion()) {
            node->change_input(
                i, TagPhi(phi, current_block_, NewNodePosition::kStart));
          }
        }
      }
    }
  }

  void EnsurePhiInputsTagged(Phi* phi);

  // Returns true if {op} is an untagging node.
  bool IsUntagging(Opcode op);

  // GetInputReplacement should be called with {old_input} being an untagging
  // operation whose input is a Phi that we've decided shouldn't be tagged. Now
  // that the Phi isn't tagged, the untagging isn't needed anymore and should
  // instead be either the Phi directly, or a conversion of the Phi to something
  // else (a Int32ToFloat64 for instance).
  ValueNode* GetInputReplacement(ValueNode* old_conversion);

  // NewNodePosition is used to represent where a new node should be inserted:
  // at the start of a block (kStart), at the end of a block (kEnd).
  enum class NewNodePosition { kStart, kEnd };

  // Returns a tagged node that represents a tagged version of {phi}.
  ValueNode* TagPhi(Phi* phi, BasicBlock* block, NewNodePosition pos);

  ValueNode* AddNode(ValueNode* node, BasicBlock* block, NewNodePosition pos);

  // Merges the nodes from {new_nodes_current_block_start_} and
  // {new_nodes_current_block_end_} into their destinations.
  void MergeNewNodesInBlock(BasicBlock* block);

  // If {block} jumps back to the start of a loop header, FixLoopPhisBackedge
  // inserts the necessary tagging on the backedge of the loop Phis of the loop
  // header.
  void FixLoopPhisBackedge(BasicBlock* block);

  // Ensures that unused conversion that have a noticable side effect (like
  // CheckedSmiUntag(float64_phi), which should ensure that float64_phi is a
  // int) are kept in the graph, despite having no uses.
  void FixRequiredConversions();

  MaglevGraphBuilder* builder_ = nullptr;
  BasicBlock* current_block_ = nullptr;

  // {new_nodes_current_block_start_}, {new_nodes_current_block_end_} and
  // are used to store new nodes added by this pass, but to delay their
  // insertion into their destination, in order to not mutate the linked list of
  // nodes of the current block while also iterating it. Nodes in
  // {new_nodes_current_block_start_} and {new_nodes_current_block_end_} will be
  // inserted respectively at the begining and the end of the current block.
  ZoneVector<Node*> new_nodes_current_block_start_;
  ZoneVector<Node*> new_nodes_current_block_end_;

  // {required_conversions_} stores conversions from tagged Phis to something,
  // which, if unused, should still be updated and kept in the graph. Such
  // conversions usually act as truncations (such as CheckedSmiUntag or
  // CheckedTruncateNumberToInt32).
  ZoneVector<ValueNode*> required_conversions_;
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_PHI_REPRESENTATION_SELECTOR_H_
