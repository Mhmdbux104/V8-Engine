// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-phi-representation-selector.h"

#include "src/handles/handles-inl.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

void MaglevPhiRepresentationSelector::Process(Phi* node,
                                              const ProcessingState&) {
  DCHECK_EQ(node->repr(), PhiRepresentation::kTagged);

  bool could_be_int32 = true, could_be_uint32 = true, could_be_float64 = true;
  for (int i = 0; i < node->input_count(); i++) {
    Node* input = node->input(i).node();
    switch (input->opcode()) {
      case Opcode::kSmiConstant:
        // Could be anything
        break;
      case Opcode::kCheckedSmiTagInt32:
        could_be_float64 = false;
        could_be_uint32 = false;
        break;
      case Opcode::kCheckedSmiTagUint32:
        could_be_float64 = false;
        could_be_int32 = false;
        break;
      case Opcode::kUnsafeSmiTag: {
        could_be_float64 = false;
        // UnsafeSmiTag can be applied to both Int32 and Uint32, we look at its
        // input to figure out what it's applied to.
        ValueNode* input_input = input->input(0).node();
        if (input_input->properties().value_representation() ==
            ValueRepresentation::kInt32) {
          could_be_uint32 = false;
        } else if (input_input->properties().value_representation() ==
                   ValueRepresentation::kUint32) {
          // TODO(dmercadier): if UnsafeSmiTag was used on a Uint32, then this
          // Uint32 was actually safe to be converted into a Int32, so this
          // shouldn't prevent us from using the Int32 representation, but we
          // have to insert a TruncateUint32ToInt32 so that the inputs of the
          // resulting Int32 Phi are indeed Int32.
          could_be_int32 = false;
        } else {
          could_be_uint32 = false;
          could_be_int32 = false;
        }
        break;
      }
      case Opcode::kInt32ToNumber:
        could_be_uint32 = false;
        could_be_float64 = false;
        break;
      case Opcode::kUint32ToNumber:
        could_be_int32 = false;
        could_be_float64 = false;
        break;
      case Opcode::kFloat64Box:
        could_be_int32 = false;
        could_be_uint32 = false;
        break;
      case Opcode::kPhi: {
        switch (input->Cast<Phi>()->repr()) {
          case PhiRepresentation::kTagged:
            EnsurePhiInputsTagged(node);
            return;
          case PhiRepresentation::kInt32:
            could_be_float64 = false;
            could_be_uint32 = false;
            break;
          case PhiRepresentation::kUint32:
            could_be_float64 = false;
            could_be_int32 = false;
            break;
          case PhiRepresentation::kFloat64:
            could_be_int32 = false;
            could_be_uint32 = false;
            break;
        }
        break;
      }
      default:
        // In all other cases, we'll leave the tagging.
        EnsurePhiInputsTagged(node);
        return;
    }
  }

  // TODO(dmercadier): remove `|| could_be_uint32` from this condition and
  // support Uint32 untagged Phis.
  if (could_be_int32 + could_be_uint32 + could_be_float64 == 0 ||
      could_be_int32 + could_be_uint32 + could_be_float64 >= 2 ||
      could_be_uint32) {
    // No possible representations, or more than 1 possible representation.
    // We'll typically end up in this case if:
    //   - All of the inputs of the Phi are SmiConstant (which can have any
    //     representation)
    //   - Some inputs are Int32 tagging and other inputs are Float64 tagging.
    // We'll just keep the Phi tagged to avoid making mistakes.
    EnsurePhiInputsTagged(node);
    return;
  }

  if (could_be_int32) {
    ConvertTaggedPhiToInt32(node);
  } else if (could_be_uint32) {
    ConvertTaggedPhiToUint32(node);
  } else {
    DCHECK(could_be_float64);
    ConvertTaggedPhiToFloat64(node);
  }
}

void MaglevPhiRepresentationSelector::EnsurePhiInputsTagged(Phi* phi) {
  // Since we are untagging some Phis, it's possible that one of the inputs of
  // {phi} is an untagged Phi. However, if this function is called, then we've
  // decided that {phi} is going to stay tagged, and thus, all of its inputs
  // should be tagged. We'll thus insert tagging operation on the untagged phi
  // inputs of {phi}.

  for (int i = 0; i < phi->input_count(); i++) {
    ValueNode* input = phi->input(i).node();
    if (Phi* phi_input = input->TryCast<Phi>()) {
      phi->set_input(
          i, TagPhi(phi_input, phi->predecessor_at(i), NewNodePosition::kEnd));
    } else {
      // Inputs of Phis that aren't Phi should always be tagged (except for the
      // phis untagged by this class, but {phi} isn't one of them).
      DCHECK(input->is_tagged());
    }
  }
}

void MaglevPhiRepresentationSelector::ConvertTaggedPhiToInt32(Phi* phi) {
  phi->set_repr(PhiRepresentation::kInt32);
  phi->change_representation(ValueRepresentation::kInt32);

  for (int i = 0; i < phi->input_count(); i++) {
    Node* input = phi->input(i).node();
    switch (input->opcode()) {
      case Opcode::kSmiConstant:
        phi->change_input(i, builder_->GetInt32Constant(
                                 input->Cast<SmiConstant>()->value().value()));
        break;
      case Opcode::kCheckedSmiTagInt32:
      case Opcode::kInt32ToNumber:
      case Opcode::kUnsafeSmiTag:
        phi->change_input(i, input->input(0).node());
        break;
      case Opcode::kPhi:
        DCHECK_EQ(input->Cast<Phi>()->repr(), PhiRepresentation::kInt32);
        break;
      default:
        UNREACHABLE();
    }
  }
}

void MaglevPhiRepresentationSelector::ConvertTaggedPhiToUint32(Phi* phi) {
  UNIMPLEMENTED();
}

void MaglevPhiRepresentationSelector::ConvertTaggedPhiToFloat64(Phi* phi) {
  phi->set_repr(PhiRepresentation::kFloat64);
  phi->change_representation(ValueRepresentation::kFloat64);

  for (int i = 0; i < phi->input_count(); i++) {
    Node* input = phi->input(i).node();
    switch (input->opcode()) {
      case Opcode::kSmiConstant:
        phi->change_input(i, builder_->GetFloat64Constant(
                                 input->Cast<SmiConstant>()->value().value()));
        break;
      case Opcode::kFloat64Box:
        phi->change_input(i, input->input(0).node());
        break;
      case Opcode::kPhi:
        DCHECK_EQ(input->Cast<Phi>()->repr(), PhiRepresentation::kFloat64);
        break;
      default:
        UNREACHABLE();
    }
  }
}

bool MaglevPhiRepresentationSelector::IsUntagging(Opcode op) {
  switch (op) {
    case Opcode::kCheckedSmiUntag:
    case Opcode::kUnsafeSmiUntag:
    case Opcode::kCheckedObjectToIndex:
    case Opcode::kCheckedTruncateNumberToInt32:
    case Opcode::kTruncateNumberToInt32:
    case Opcode::kCheckedFloat64Unbox:
      return true;
    default:
      return false;
  }
}

ValueNode* MaglevPhiRepresentationSelector::GetInputReplacement(
    ValueNode* old_input) {
  DCHECK_EQ(old_input->input_count(), 1);
  Phi* phi = old_input->input(0).node()->Cast<Phi>();

  switch (old_input->opcode()) {
    case Opcode::kCheckedSmiUntag:
    case Opcode::kUnsafeSmiUntag:
    case Opcode::kCheckedObjectToIndex:
    case Opcode::kCheckedTruncateNumberToInt32:
    case Opcode::kTruncateNumberToInt32: {
      old_input->kill();
      // The input is used as a Int32
      switch (phi->repr()) {
        case PhiRepresentation::kInt32:
          return phi;
        case PhiRepresentation::kUint32:
          // convert from Uint32 to Int32
          UNIMPLEMENTED();
        case PhiRepresentation::kFloat64: {
          // convert from Float64 to Int32
          // We reuse the deopt state from {old_input}, so we have to insert the
          // new node right after {old_input}, so that the deopt state is still
          // valid.
          ValueNode* new_input =
              NodeBase::New<CheckedTruncateFloat64ToInt32,
                            std::initializer_list<ValueNode*>>(
                  builder_->zone(),
                  old_input->eager_deopt_info()->top_frame().clone(
                      builder_->zone()),
                  old_input->eager_deopt_info()->feedback_to_update(), {phi});
          return AddNode(new_input, current_block_, NewNodePosition::kAfterNode,
                         old_input);
        }
        case PhiRepresentation::kTagged:
          return old_input;
      }
    }
    case Opcode::kCheckedFloat64Unbox: {
      old_input->kill();
      // The input is used as a Float64
      switch (phi->repr()) {
        case PhiRepresentation::kFloat64:
          return phi;
        case PhiRepresentation::kInt32:
          // convert from Int32 to Float64
          return AddNode(
              NodeBase::New<ChangeInt32ToFloat64>(builder_->zone(), {phi}),
              current_block_, NewNodePosition::kStart);
        case PhiRepresentation::kUint32:
          // convert from Uint32 to Float64
          UNIMPLEMENTED();
        case PhiRepresentation::kTagged:
          return old_input;
      }
    }
    default:
      UNREACHABLE();
  }
}

ValueNode* MaglevPhiRepresentationSelector::TagPhi(Phi* phi, BasicBlock* block,
                                                   NewNodePosition pos) {
  switch (phi->repr()) {
    case PhiRepresentation::kFloat64:
      return AddNode(NodeBase::New<Float64Box>(builder_->zone(), {phi}), block,
                     pos);
    case PhiRepresentation::kInt32:
      return AddNode(NodeBase::New<Int32ToNumber>(builder_->zone(), {phi}),
                     block, pos);
    case PhiRepresentation::kUint32:
      return AddNode(NodeBase::New<Uint32ToNumber>(builder_->zone(), {phi}),
                     block, pos);
    case PhiRepresentation::kTagged:
      return phi;
  }
}

void MaglevPhiRepresentationSelector::FixLoopPhisBackedge(BasicBlock* block) {
  // TODO(dmercadier): it would be interesting to compute a fix point for loop
  // phis, or at least to go over the loop header twice.
  if (!block->has_phi()) return;
  for (Phi* phi : *block->phis()) {
    if (phi->repr() == PhiRepresentation::kTagged) {
      int last_input_idx = phi->input_count() - 1;
      if (Phi* input_phi = phi->input(last_input_idx).node()->TryCast<Phi>()) {
        if (input_phi->repr() != PhiRepresentation::kTagged) {
          // The tagging node that TagPhi will insert will be put into
          // {new_nodes_current_block_end_}, which will eventually be inserted
          // at the end of the current block.
          phi->set_input(last_input_idx, TagPhi(input_phi, current_block_,
                                                NewNodePosition::kEnd));
        }
      }
    }
  }
}

ValueNode* MaglevPhiRepresentationSelector::AddNode(
    ValueNode* node, BasicBlock* block, NewNodePosition pos,
    base::Optional<ValueNode*> after_this) {
  if (after_this.has_value()) {
    DCHECK_EQ(pos, NewNodePosition::kAfterNode);
    new_nodes_after_other_.push_back({node, after_this.value()});
  } else if (block == current_block_) {
    // When adding an Node in the current block, we delay until we've finished
    // processing the current block, to avoid mutating the list of nodes while
    // we're iterating it.
    if (pos == NewNodePosition::kStart) {
      new_nodes_current_block_start_.push_back(node);
    } else {
      new_nodes_current_block_end_.push_back(node);
    }
  } else {
    // However, when adding a node in a predecessor, the node won't be used
    // until the current block, and it might be using nodes computed in the
    // predecessor, so we add it at the end of the predecessor.
    DCHECK_EQ(pos, NewNodePosition::kEnd);
    block->nodes().Add(node);
  }
  if (builder_->has_graph_labeller()) {
    builder_->graph_labeller()->RegisterNode(node);
  }
  return node;
}

void MaglevPhiRepresentationSelector::MergeNewNodesInBlock(BasicBlock* block) {
  if (block != nullptr && !new_nodes_current_block_start_.empty()) {
    for (Node* node : new_nodes_current_block_start_) {
      block->nodes().AddFront(node);
    }
  }
  new_nodes_current_block_start_.clear();

  if (block != nullptr && !new_nodes_current_block_end_.empty()) {
    for (Node* node : new_nodes_current_block_end_) {
      block->nodes().Add(node);
    }
  }
  new_nodes_current_block_end_.clear();

  if (block != nullptr && !new_nodes_after_other_.empty()) {
    for (auto pair : new_nodes_after_other_) {
      block->nodes().AddAfter(pair.second, pair.first);
    }
  }
  new_nodes_after_other_.clear();
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
