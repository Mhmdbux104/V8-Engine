// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-phi-representation-selector.h"

#include "src/handles/handles-inl.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

namespace {

// constexpr int representation_mask_for(ValueRepresentation r) {
//   if (r == ValueRepresentation::kTagged) return 0;
//   return 1 << static_cast<int>(r);
// }

constexpr int relaxed_representation_mask_for(ValueRepresentation r) {
  switch (r) {
    case ValueRepresentation::kTagged:
    case ValueRepresentation::kFloat64:
      return representation_mask_for(r);
    case ValueRepresentation::kInt32:
      return representation_mask_for(r) |
             representation_mask_for(ValueRepresentation::kFloat64);
    case ValueRepresentation::kUint32:
      return representation_mask_for(r) |
             representation_mask_for(ValueRepresentation::kFloat64);
    default:
      UNREACHABLE();
  }
}

}  // namespace

void MaglevPhiRepresentationSelector::Process(Phi* node,
                                              const ProcessingState&) {
  DCHECK_EQ(node->value_representation(), ValueRepresentation::kTagged);

  if (node->is_exception_phi()) {
    // Exception phis have no inputs (or, at least, none accessible through
    // `node->input(...)`), so we don't know if the inputs could be untagged or
    // not, so we just keep those Phis tagged.
    return;
  }

  unsigned int representation_mask =
      representation_mask_for(ValueRepresentation::kFloat64) |
      representation_mask_for(ValueRepresentation::kInt32) |
      representation_mask_for(ValueRepresentation::kUint32) |
      representation_mask_for(ValueRepresentation::kTagged);
  unsigned int relaxed_representation_mask = representation_mask;

  // We negate the Uint32 from {representation_mask} from the start in order to
  // disable Uint32 untagged Phis for now, because they don't seem very useful,
  // and this simplifies things a little bit.
  // TODO(dmercadier): evaluate what benefits untagged Uint32 Phis would bring,
  // and consider allowing them.
  representation_mask &= ~representation_mask_for(ValueRepresentation::kUint32);
  relaxed_representation_mask &=
      ~representation_mask_for(ValueRepresentation::kUint32);

  for (int i = 0; i < node->input_count(); i++) {
    Node* input = node->input(i).node();
    if (input->Is<SmiConstant>()) {
      // Could be any representation
    } else if (Constant* constant = input->TryCast<Constant>()) {
      if (constant->object().IsHeapNumber()) {
        representation_mask &=
            representation_mask_for(ValueRepresentation::kFloat64);
        relaxed_representation_mask &=
            relaxed_representation_mask_for(ValueRepresentation::kFloat64);
      } else {
        // Not a Constant that we can untag.
        representation_mask = 0;
        relaxed_representation_mask = 0;
        break;
      }
    } else if (input->properties().is_conversion()) {
      DCHECK_EQ(input->input_count(), 1);
      representation_mask &= representation_mask_for(
          input->input(0).node()->properties().value_representation());
      if (!node->is_backedge_offset(i)) {
        // We allow to add any conversion on the backedge, so we only update
        // {relaxed_representation_mask} for non-backedge inputs.
        relaxed_representation_mask &= relaxed_representation_mask_for(
            input->input(0).node()->properties().value_representation());
      }
    } else if (Phi* input_phi = input->TryCast<Phi>()) {
      if (input_phi->value_representation() != ValueRepresentation::kTagged) {
        representation_mask &=
            representation_mask_for(input_phi->value_representation());
        if (!node->is_backedge_offset(i)) {
          // We allow to add any conversion on the backedge, so we only update
          // {relaxed_representation_mask} for non-backedge inputs.
          relaxed_representation_mask &= relaxed_representation_mask_for(
              input_phi->value_representation());
        }
      } else {
        if (!node->is_backedge_offset(i)) {
          // We've already processed this Phi and we've already decided to not
          // untag it.
          representation_mask = 0;
          relaxed_representation_mask = 0;
          break;
        } else {
          // This is a backedge, so it's possible that it'll get untagged later.
          // In doubt, we don't update {representation_mask}, since we allow
          // ourselves to insert any conversion on the backedge.
        }
      }
    } else {
      representation_mask = 0;
      if (!node->is_backedge_offset(i)) {
        relaxed_representation_mask = 0;
      }
      break;
    }
  }

  int use_mask = node->get_uses_repr_mask();

  // To select the representation:
  //   - if relaxed_representation_mask is 0, leave tagged.
  //   - if relaxed_representation_mask is non-0
  //     * if its relaxed_representation_mask has Float64/Int32 and uses have
  //       Float64, then Float64
  //     * else if its representation_mask has Int32 and uses have Int32, then
  //       Int32
  //     * else, Tagged

  if ((relaxed_representation_mask &
       relaxed_representation_mask_for(ValueRepresentation::kFloat64)) &&
      (use_mask & representation_mask_for(ValueRepresentation::kFloat64)) &&
      !(use_mask & representation_mask_for(ValueRepresentation::kTagged))) {
    // Float64/Int32 inputs, at least one Float64 use, and no Tagged uses
    //   -> Float64 Phi.
    return ConvertTaggedPhiTo(node, ValueRepresentation::kFloat64);
  }

  if ((representation_mask &
       representation_mask_for(ValueRepresentation::kInt32)) &&
      (use_mask & representation_mask_for(ValueRepresentation::kInt32))) {
    // Int32 inputs, and at least one  Int32 use -> Int32 Phi.
    return ConvertTaggedPhiTo(node, ValueRepresentation::kInt32);
  }

  if ((relaxed_representation_mask &
       relaxed_representation_mask_for(ValueRepresentation::kFloat64)) &&
      (use_mask == representation_mask_for(ValueRepresentation::kInt32))) {
    // Float64/Int32 inputs at only Int32 uses -> Float64 Phi
    return ConvertTaggedPhiTo(node, ValueRepresentation::kFloat64);
  }

  // We don't untag the Phi. This could be because:
  //  - We don't have a simple way to untag inputs (ie, inputs aren't simply
  //    Tagging nodes).
  //  - We could untag the Phi (based on its inputs), but uses don't justify
  //    that:
  //    * We could untag as Int32, but the Phi has no Int32 uses.
  //    * We could untag as Float64, but the Phi has a Tagged use (which will
  //      require an additional (expensive) Float64Box).
  //    * We could untag as Float64, but the Phi has both Tagged and Int32 uses.
  //      Note that this case is a little bit borderline: untagging could make
  //      sense in that case, if the Float64 inputs have no Tagged alternatives
  //      available (except the one created for the Phi input). However, if the
  //      Float64 inputs had other Tagged alternative, then we're going to untag
  //      them and retag the Phi later.

  EnsurePhiInputsTagged(node);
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

namespace {

base::Optional<Opcode> GetOpcodeForConversion(ValueRepresentation from,
                                              ValueRepresentation to,
                                              bool truncating) {
  DCHECK_NE(to, ValueRepresentation::kTagged);

  static_assert(static_cast<int>(ValueRepresentation::kTagged) == 0);
  static_assert(static_cast<int>(ValueRepresentation::kInt32) == 1);
  static_assert(static_cast<int>(ValueRepresentation::kUint32) == 2);
  static_assert(static_cast<int>(ValueRepresentation::kFloat64) == 3);

  constexpr int kNumberOfValueRepresentation = 4;

  int truncate_offset = 0;
  if (from == ValueRepresentation::kFloat64 && truncating) {
    truncate_offset = kNumberOfValueRepresentation;
  }

  static base::Optional<Opcode> conversion_table[] = {
      // Tagged ->
      base::nullopt,             // -> Tagged
      Opcode::kCheckedSmiUntag,  // -> Int32
      base::nullopt,             // -> Uint32
      // ^ we don't have Untagged Uint32 Phis, so we don't need this conversion
      Opcode::kCheckedFloat64Unbox,  // -> Float64

      // Int32 ->
      Opcode::kInt32ToNumber,         // -> Tagged
      base::nullopt,                  // -> Int32
      Opcode::kCheckedInt32ToUint32,  // -> Uint32
      Opcode::kChangeInt32ToFloat64,  // -> Float64

      // Uint32 ->
      Opcode::kUint32ToNumber,         // -> Tagged
      Opcode::kCheckedUint32ToInt32,   // -> Int32
      base::nullopt,                   // -> Uint32
      Opcode::kChangeUint32ToFloat64,  // -> Float64

      // Float64 ->
      Opcode::kFloat64Box,                     // -> Tagged
      Opcode::kCheckedTruncateFloat64ToInt32,  // -> Int32
      base::nullopt,                           // -> Uint32
      // ^ The graph builder never inserts Tagged->Uint32 conversions, so we
      // don't have to handle this case.
      base::nullopt,  // -> Float64

      // Truncating Float64 ->
      base::nullopt,  // -> Tagged
      // ^ Malgev doesn't have a truncating float64 tagging node (and this
      // function should never be called with `truncating = true` and `from/to =
      // Float64/Tagged`).
      Opcode::kTruncateFloat64ToInt32,  // -> Int32
      base::nullopt,                    // -> Uint32
      // ^ The graph builder never inserts Tagged->Uint32 conversions, so we
      // don't have to handle this case.
      base::nullopt  // -> Float64
  };

  return conversion_table[(static_cast<int>(from)) *
                              kNumberOfValueRepresentation +
                          static_cast<int>(to) + truncate_offset];
}

}  // namespace

void MaglevPhiRepresentationSelector::ConvertTaggedPhiTo(
    Phi* phi, ValueRepresentation repr) {
  phi->change_representation(repr);

  for (int i = 0; i < phi->input_count(); i++) {
    ValueNode* input = phi->input(i).node();
    if (input->Is<SmiConstant>()) {
      switch (repr) {
        case ValueRepresentation::kInt32:
          phi->change_input(i,
                            builder_->GetInt32Constant(
                                input->Cast<SmiConstant>()->value().value()));
          break;
        case ValueRepresentation::kFloat64:
          phi->change_input(i,
                            builder_->GetFloat64Constant(
                                input->Cast<SmiConstant>()->value().value()));
          break;
        case ValueRepresentation::kUint32:
          UNIMPLEMENTED();
        default:
          UNREACHABLE();
      }
    } else if (Constant* constant = input->TryCast<Constant>()) {
      DCHECK(constant->object().IsHeapNumber());
      DCHECK_EQ(repr, ValueRepresentation::kFloat64);
      phi->change_input(i, builder_->GetFloat64Constant(
                               constant->object().AsHeapNumber().value()));
    } else if (input->properties().is_conversion()) {
      // Unwrapping the conversion.
      DCHECK_EQ(input->value_representation(), ValueRepresentation::kTagged);
      if (input->input(0).node()->value_representation() == repr) {
        phi->set_input(i, input->input(0).node());
      } else {
        // Needs to insert a new conversion.
        ValueRepresentation from_repr =
            input->input(0).node()->value_representation();
        DCHECK(repr == ValueRepresentation::kFloat64 &&
               (from_repr == ValueRepresentation::kInt32 ||
                from_repr == ValueRepresentation::kUint32));
        if (from_repr == ValueRepresentation::kInt32) {
          phi->set_input(
              i, AddNode(NodeBase::New<ChangeInt32ToFloat64>(
                             builder_->zone(), {input->input(0).node()}),
                         phi->predecessor_at(i), NewNodePosition::kEnd));
        } else if (from_repr == ValueRepresentation::kUint32) {
          phi->set_input(
              i, AddNode(NodeBase::New<ChangeUint32ToFloat64>(
                             builder_->zone(), {input->input(0).node()}),
                         phi->predecessor_at(i), NewNodePosition::kEnd));
        } else {
          UNREACHABLE();
        }
      }
    } else if (Phi* input_phi = input->TryCast<Phi>()) {
      if (input_phi->value_representation() != repr) {
        switch (input_phi->value_representation()) {
          case ValueRepresentation::kInt32:
            DCHECK_EQ(repr, ValueRepresentation::kFloat64);
            phi->set_input(
                i, AddNode(NodeBase::New<ChangeInt32ToFloat64>(builder_->zone(),
                                                               {input_phi}),
                           phi->predecessor_at(i), NewNodePosition::kEnd));
            break;
          case ValueRepresentation::kFloat64:
            DCHECK_EQ(repr, ValueRepresentation::kInt32);
            // We shouldn't have Float64 values floating in a Int32 phi. Except
            // that we kinda can, because the Backedge could be Float64... TODO:
            // figure out a solution.
            UNIMPLEMENTED();
            // phi->set_input(
            //     i, AddNode(NodeBase::New<TruncateFloat64ToInt32>(
            //                    builder_->zone(), {input_phi}),
            //                phi->predecessor_at(i), NewNodePosition::kEnd));
            // break;
          case ValueRepresentation::kTagged:
            // This is an issue because Tagged->Int32 and Tagged->Float64
            // conversions can deopt, which means that we need a frame state
            // here...
            DCHECK(repr == ValueRepresentation::kInt32 ||
                   repr == ValueRepresentation::kFloat64);
            // The only times we eagerly untag is on loop backedges
            DCHECK(i == phi->input_count() - 1 && phi->is_loop_phi());
            if (repr == ValueRepresentation::kInt32) {
              DeoptFrame deopt_frame =
                  *phi->merge_state()->backedge_deopt_frame();
              phi->set_input(
                  i, AddNode(NodeBase::New<CheckedSmiUntag,
                                           std::initializer_list<ValueNode*>>(
                                 builder_->zone(), std::move(deopt_frame),
                                 compiler::FeedbackSource(), {input_phi}),
                             phi->predecessor_at(i), NewNodePosition::kEnd));
            } else {
              DCHECK_EQ(repr, ValueRepresentation::kFloat64);
              DeoptFrame deopt_frame =
                  *phi->merge_state()->backedge_deopt_frame();
              phi->set_input(
                  i, AddNode(NodeBase::New<CheckedFloat64Unbox,
                                           std::initializer_list<ValueNode*>>(
                                 builder_->zone(), std::move(deopt_frame),
                                 compiler::FeedbackSource(), {input_phi}),
                             phi->predecessor_at(i), NewNodePosition::kEnd));
            }
            break;
          case ValueRepresentation::kUint32:
          case ValueRepresentation::kWord64:
            UNREACHABLE();
        }
      }
    } else {
      DCHECK(phi->is_loop_phi() && phi->is_backedge_offset(i));
      base::Optional<Opcode> needed_conversion =
          GetOpcodeForConversion(ValueRepresentation::kTagged, repr, false);
      DCHECK(needed_conversion.has_value());
      DeoptFrame deopt_frame = *phi->merge_state()->backedge_deopt_frame();
      switch (*needed_conversion) {
        case Opcode::kCheckedSmiUntag:
          phi->set_input(
              i, AddNode(NodeBase::New<CheckedSmiUntag,
                                       std::initializer_list<ValueNode*>>(
                             builder_->zone(), std::move(deopt_frame),
                             compiler::FeedbackSource(), {input}),
                         phi->predecessor_at(i), NewNodePosition::kEnd));
          break;
        case Opcode::kCheckedFloat64Unbox:
          phi->set_input(
              i, AddNode(NodeBase::New<CheckedFloat64Unbox,
                                       std::initializer_list<ValueNode*>>(
                             builder_->zone(), std::move(deopt_frame),
                             compiler::FeedbackSource(), {input}),
                         phi->predecessor_at(i), NewNodePosition::kEnd));
          break;
        default:
          UNREACHABLE();
      }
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
    case Opcode::kUnsafeFloat64Unbox:
      return true;
    default:
      return false;
  }
}

void MaglevPhiRepresentationSelector::UpdateUntagging(
    ValueNode* old_untagging) {
  DCHECK_EQ(old_untagging->input_count(), 1);
  DCHECK(old_untagging->input(0).node()->Is<Phi>());

  ValueRepresentation from_repr =
      old_untagging->input(0).node()->value_representation();
  ValueRepresentation to_repr = old_untagging->value_representation();

  // Since initially Phis are tagged, it would make not sense for
  // {old_conversion} to convert a Phi to a Tagged value.
  DCHECK_NE(to_repr, ValueRepresentation::kTagged);
  // The graph builder never inserts Tagged->Uint32 conversions (and thus, we
  // don't handle them in GetOpcodeForCheckedConversion).
  DCHECK_NE(to_repr, ValueRepresentation::kUint32);

  if (from_repr == ValueRepresentation::kTagged) {
    // The Phi hasn't been untagged, so we leave the conversion as it is.
    return;
  }

  if (from_repr == to_repr) {
    old_untagging->OverwriteWith(Opcode::kIdentity, Identity::kProperties);
    return;
  }

  if (old_untagging->Is<UnsafeSmiUntag>()) {
    // UnsafeSmiTag are only inserted when the node is a known Smi. If the
    // current phi has a Float64/Uint32 representation, then we can safely
    // truncate it to Int32, because we know that the Float64/Uint32 fits in a
    // Smi, and therefore in a Int32.
    if (from_repr == ValueRepresentation::kFloat64) {
      old_untagging->OverwriteWith(Opcode::kUnsafeTruncateFloat64ToInt32,
                                   UnsafeTruncateFloat64ToInt32::kProperties);
    } else if (from_repr == ValueRepresentation::kUint32) {
      old_untagging->OverwriteWith(Opcode::kUnsafeTruncateUint32ToInt32,
                                   UnsafeTruncateUint32ToInt32::kProperties);
    } else {
      DCHECK_EQ(from_repr, ValueRepresentation::kInt32);
      old_untagging->OverwriteWith(Opcode::kIdentity, Identity::kProperties);
    }
    return;
  }

  // The graph builder inserts 3 kind of Tagged->Int32 conversions that can have
  // heap number as input: CheckedTruncateNumberToInt32, which truncates its
  // input (and deopts if it's not a HeapNumber), TruncateNumberToInt32, which
  // truncates its input (assuming that it's indeed a HeapNumber) and
  // CheckedSmiTag, which deopts on non-smi inputs. The first 2 cannot deopt if
  // we have Float64 phi and will happily truncate it, but the 3rd one should
  // deopt if it cannot be converted without loss of precision.
  bool conversion_is_truncating_float64 =
      old_untagging->Is<CheckedTruncateNumberToInt32>() ||
      old_untagging->Is<TruncateNumberToInt32>();

  base::Optional<Opcode> needed_conversion = GetOpcodeForConversion(
      from_repr, to_repr, conversion_is_truncating_float64);

  DCHECK(needed_conversion.has_value());

  if (*needed_conversion != old_untagging->opcode()) {
    old_untagging->OverwriteWith(*needed_conversion);
  }
}

ValueNode* MaglevPhiRepresentationSelector::TagPhi(Phi* phi, BasicBlock* block,
                                                   NewNodePosition pos) {
  switch (phi->value_representation()) {
    case ValueRepresentation::kFloat64:
      return AddNode(NodeBase::New<Float64Box>(builder_->zone(), {phi}), block,
                     pos);
    case ValueRepresentation::kInt32:
      return AddNode(NodeBase::New<Int32ToNumber>(builder_->zone(), {phi}),
                     block, pos);
    case ValueRepresentation::kUint32:
      return AddNode(NodeBase::New<Uint32ToNumber>(builder_->zone(), {phi}),
                     block, pos);
    case ValueRepresentation::kTagged:
      return phi;
    case ValueRepresentation::kWord64:
      UNREACHABLE();
  }
}

void MaglevPhiRepresentationSelector::FixLoopPhisBackedge(BasicBlock* block) {
  // TODO(dmercadier): it would be interesting to compute a fix point for loop
  // phis, or at least to go over the loop header twice.
  if (!block->has_phi()) return;
  for (Phi* phi : *block->phis()) {
    if (phi->value_representation() == ValueRepresentation::kTagged) {
      int last_input_idx = phi->input_count() - 1;
      if (phi->input(last_input_idx).node()->value_representation() !=
          ValueRepresentation::kTagged) {
        // Since all Phi inputs are initially tagged, the fact that the backedge
        // is not tagged means that it's a Phi that we recently untagged.
        DCHECK(phi->input(last_input_idx).node()->Is<Phi>());
        phi->set_input(last_input_idx,
                       TagPhi(phi->input(last_input_idx).node()->Cast<Phi>(),
                              current_block_, NewNodePosition::kEnd));
      }
    }
  }
}

ValueNode* MaglevPhiRepresentationSelector::AddNode(ValueNode* node,
                                                    BasicBlock* block,
                                                    NewNodePosition pos) {
  if (block == current_block_) {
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
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
