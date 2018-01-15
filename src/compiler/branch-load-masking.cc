// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/branch-load-masking.h"

#include "src/compiler/js-graph.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node-aux-data.h"
#include "src/compiler/schedule.h"

namespace v8 {
namespace internal {
namespace compiler {

BranchLoadMasking::BranchLoadMasking(JSGraph* js_graph, Schedule* schedule,
                                     Zone* temp_zone,
                                     SourcePositionTable* source_positions)
    : js_graph_(js_graph),
      schedule_(schedule),
      temp_zone_(temp_zone),
      //      source_positions_(source_positions),
      replacement_placeholder_(graph()->NewNode(common()->Dead())) {}

Graph* BranchLoadMasking::graph() const { return js_graph_->graph(); }

Isolate* BranchLoadMasking::isolate() const { return jsgraph()->isolate(); }

CommonOperatorBuilder* BranchLoadMasking::common() const {
  return js_graph_->common();
}

MachineOperatorBuilder* BranchLoadMasking::machine() const {
  return js_graph_->machine();
}

struct MaskingReductionState {
  Node* effect = nullptr;
  Node* control = nullptr;
  Node* mask = nullptr;
};

struct BlockPosition {
  BasicBlock* block = nullptr;
  size_t index = 0;

  Node* GetNode() const { return block->NodeAt(index); }
  void Advance() { index++; }
  bool AtEnd() const { return index == block->NodeCount(); }
};

struct BlockEffectAndMask {
  MaskingReductionState state;
  Node* loop_phi_mask = nullptr;  // Only used for loops.

  Node* effect() const { return state.effect; }
  void set_effect(Node* effect) { state.effect = effect; }

  Node* mask() const { return state.mask; }
  void set_mask(Node* mask) { state.mask = mask; }
};

namespace {

// Effect phis that need to be updated after the first pass.
struct PendingEffectPhi {
  Node* effect_phi;
  BasicBlock* block;

  PendingEffectPhi(Node* effect_phi, BasicBlock* block)
      : effect_phi(effect_phi), block(block) {}
};

bool HasIncomingBackEdges(BasicBlock* block) {
  for (BasicBlock* pred : block->predecessors()) {
    if (pred->rpo_number() >= block->rpo_number()) {
      return true;
    }
  }
  return false;
}

void UpdateEffectPhi(Node* node, BasicBlock* block,
                     ZoneVector<BlockEffectAndMask>* block_effects,
                     JSGraph* jsgraph) {
  // Update all inputs to an effect phi with the effects from the given
  // block->effect map.
  DCHECK_EQ(IrOpcode::kEffectPhi, node->opcode());
  DCHECK_EQ(static_cast<size_t>(node->op()->EffectInputCount()),
            block->PredecessorCount());
  for (int i = 0; i < node->op()->EffectInputCount(); i++) {
    Node* input = node->InputAt(i);
    BasicBlock* predecessor = block->PredecessorAt(static_cast<size_t>(i));
    Node* block_effect = ((*block_effects)[predecessor->rpo_number()]).effect();
    if (input != block_effect) {
      node->ReplaceInput(i, block_effect);
    }
  }
}

void UpdateNodeWithState(Node* node, MaskingReductionState* state) {
  // If the node takes an effect, replace with the current one.
  if (node->op()->EffectInputCount() > 0) {
    DCHECK_EQ(1, node->op()->EffectInputCount());
    Node* input_effect = NodeProperties::GetEffectInput(node);

    if (input_effect != state->effect) {
      NodeProperties::ReplaceEffectInput(node, state->effect);
    }
  }

  // If the node produces an effect, update our current effect.
  if (node->op()->EffectOutputCount() > 0) {
    DCHECK_EQ(1, node->op()->EffectOutputCount());
    state->effect = node;
  }
}

}  // namespace

void BranchLoadMasking::ProcessNode(BlockPosition* pos,
                                    MaskingReductionState* state) {
  Node* node = pos->GetNode();

  UpdateNodeWithState(node, state);

  switch (node->opcode()) {
    case IrOpcode::kStart:
      return ReduceStart(pos, state);
    case IrOpcode::kLoad:
      return ReduceLoad(pos, state);
    case IrOpcode::kDeoptimizeIf:
    // return ReduceDeoptimizeIf(node);
    case IrOpcode::kDeoptimizeUnless:
    // return ReduceDeoptimizeUnless(node);
    case IrOpcode::kCall:
    default:
      pos->Advance();
      break;
  }
}

void BranchLoadMasking::InsertNode(BlockPosition* pos, Node* node) {
  pos->block->InsertNode(pos->index, node);
  pos->Advance();
}

void BranchLoadMasking::ReduceStart(BlockPosition* pos,
                                    MaskingReductionState* state) {}

void BranchLoadMasking::ReduceLoad(BlockPosition* pos,
                                   MaskingReductionState* state) {
  CHECK_NOT_NULL(state->mask);
  Node* load = pos->GetNode();
  DCHECK_EQ(IrOpcode::kLoad, load->opcode());
  LoadRepresentation repr = LoadRepresentationOf(load->op());
  if (repr == MachineType::TaggedPointer()) return;
  if (NodeProperties::GetValueInput(load, 0)->opcode() ==
      IrOpcode::kExternalConstant) {
    pos->Advance();
    return;
  }
  Node* mask = state->mask;
  if (machine()->Is64()) {
    mask = graph()->NewNode(machine()->ChangeInt32ToInt64(), mask);
    InsertNode(pos, mask);
  }
  mask = graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(0),
                          state->mask);
  InsertNode(pos, mask);
  if (repr.representation() == MachineType::PointerRepresentation()) {
    pos->Advance();  // Skip the load
    NodeProperties::ReplaceUses(load, replacement_placeholder_, load);
    Node* masked_result = graph()->NewNode(machine()->WordAnd(), load, mask);
    InsertNode(pos, masked_result);
    NodeProperties::ReplaceUses(replacement_placeholder_, masked_result);
  } else if (repr.IsTagged()) {
    pos->Advance();  // Skip the load
    NodeProperties::ReplaceUses(load, replacement_placeholder_, load);
    Node* control = NodeProperties::GetControlInput(load);
    Node* value = load;
    value = state->effect = graph()->NewNode(machine()->BitcastTaggedToWord(),
                                             value, state->effect, control);
    InsertNode(pos, value);
    value = graph()->NewNode(machine()->WordAnd(), value, mask);
    InsertNode(pos, value);
    value = state->effect = graph()->NewNode(machine()->BitcastWordToTagged(),
                                             value, state->effect, control);
    InsertNode(pos, value);
    NodeProperties::ReplaceUses(replacement_placeholder_, value);
  } else {
    // TODO(jarin) Handle the word case separately, let only float64 case go
    // through here.
    Node* address = NodeProperties::GetValueInput(load, 0);
    address = graph()->NewNode(machine()->WordAnd(), address, mask);
    InsertNode(pos, address);
    NodeProperties::ReplaceValueInput(load, address, 0);
    pos->Advance();  // Skip the load
  }
}

void BranchLoadMasking::ProcessControlNode(BlockPosition* pos,
                                           MaskingReductionState* state) {
  //  Node* node = pos->block->control_input();
  //  switch (node->opcode()) {}
  UNREACHABLE();
}

void BranchLoadMasking::CreateAndSetMaskPhi(
    ZoneVector<BlockEffectAndMask>* block_effect_mask, BlockPosition* pos,
    MaskingReductionState* state, NodeVector* inputs_buffer) {
  Node* mask =
      (*block_effect_mask)[pos->block->PredecessorAt(0)->rpo_number()].mask();
  int predecessor_count = static_cast<int>(pos->block->PredecessorCount());
  inputs_buffer->clear();
  inputs_buffer->resize(pos->block->PredecessorCount(), mask);
  inputs_buffer->push_back(state->control);

  state->mask = graph()->NewNode(
      common()->Phi(MachineRepresentation::kWord32, predecessor_count),
      predecessor_count + 1, &(inputs_buffer->front()));
  InsertNode(pos, state->mask);
}

void BranchLoadMasking::UpdateMaskPhi(
    Node* mask_phi, ZoneVector<BlockEffectAndMask>* block_effect_mask,
    BlockPosition* pos) {
  DCHECK_EQ(IrOpcode::kPhi, mask_phi->opcode());

  int predecessor_count = static_cast<int>(pos->block->PredecessorCount());
  DCHECK_EQ(predecessor_count + 1, mask_phi->InputCount());
  for (int i = 0; i < predecessor_count; i++) {
    Node* mask =
        (*block_effect_mask)[pos->block->PredecessorAt(i)->rpo_number()].mask();
    mask_phi->ReplaceInput(i, mask);
  }
}

void BranchLoadMasking::UpdateMaskAtBlockStart(
    ZoneVector<BlockEffectAndMask>* block_effect_mask, BlockPosition* pos,
    MaskingReductionState* state, NodeVector* inputs_buffer) {
  switch (state->control->opcode()) {
    case IrOpcode::kStart: {
      CHECK_NULL(state->mask);
      state->mask = graph()->NewNode(common()->Int32Constant(1));
      InsertNode(pos, state->mask);
      break;
    }
    case IrOpcode::kLoop: {
      // Create a phi for the mask and record it in the state.
      CreateAndSetMaskPhi(block_effect_mask, pos, state, inputs_buffer);
      (*block_effect_mask)[pos->block->rpo_number()].loop_phi_mask =
          state->mask;
      break;
    }
    case IrOpcode::kMerge:
      // Create a phi for the mask, and add it.
      CreateAndSetMaskPhi(block_effect_mask, pos, state, inputs_buffer);
      UpdateMaskPhi(state->mask, block_effect_mask, pos);
      break;

    case IrOpcode::kIfTrue: {
      Node* branch = pos->block->PredecessorAt(0)->control_input();
      DCHECK_EQ(IrOpcode::kBranch, branch->opcode());
      Node* condition = branch->InputAt(0);
      state->mask =
          graph()->NewNode(machine()->Word32And(), state->mask, condition);
      InsertNode(pos, state->mask);
      break;
    }
    case IrOpcode::kIfFalse: {
      Node* branch = pos->block->PredecessorAt(0)->control_input();
      DCHECK_EQ(IrOpcode::kBranch, branch->opcode());
      Node* condition = branch->InputAt(0);
      Node* inverted_condition = graph()->NewNode(
          machine()->Int32Sub(), jsgraph()->Int32Constant(1), condition);
      InsertNode(pos, inverted_condition);
      state->mask =
          graph()->NewNode(machine()->Word32And(), state->mask, condition);
      InsertNode(pos, state->mask);
      break;
    }
    default:
      break;
  }
}

void BranchLoadMasking::Run() {
  ZoneVector<BlockEffectAndMask> block_effect_mask(schedule()->RpoBlockCount(),
                                                   temp_zone());
  ZoneVector<PendingEffectPhi> pending_effect_phis(temp_zone());
  NodeVector inputs_buffer(temp_zone());

  for (BasicBlock* block : *(schedule()->rpo_order())) {
    BlockPosition position{block, 0u};
    MaskingReductionState state;

    // The control node should be the first.
    state.control = position.GetNode();
    DCHECK(NodeProperties::IsControl(state.control));
    // Skip the control node.
    position.Advance();

    // Iterate over the phis and update the effect phis.
    Node* effect_phi = nullptr;
    Node* terminate = nullptr;
    for (; !position.AtEnd(); position.Advance()) {
      Node* node = position.GetNode();
      // Only go through the phis and effect phis.
      if (node->opcode() == IrOpcode::kEffectPhi) {
        // There should be at most one effect phi in a block.
        DCHECK_NULL(effect_phi);
        // IfException blocks should not have effect phis.
        DCHECK_NE(IrOpcode::kIfException, state.control->opcode());
        effect_phi = node;
      } else if (node->opcode() == IrOpcode::kPhi) {
        // Just skip phis.
      } else if (node->opcode() == IrOpcode::kTerminate) {
        DCHECK_NULL(terminate);
        terminate = node;
      } else {
        break;
      }
    }

    if (effect_phi) {
      // Make sure we update the inputs to the incoming blocks' effects.
      if (HasIncomingBackEdges(block)) {
        // In case of loops, we do not update the effect phi immediately
        // because the back predecessor has not been handled yet. We just
        // record the effect phi for later processing.
        pending_effect_phis.push_back(PendingEffectPhi(effect_phi, block));
      } else {
        UpdateEffectPhi(effect_phi, block, &block_effect_mask, jsgraph());
      }
    }

    Node* effect = effect_phi;
    if (effect == nullptr) {
      // There was no effect phi.

      if (block == schedule()->start()) {
        // Start block => effect is start.
        DCHECK_EQ(graph()->start(), state.control);
        effect = graph()->start();
      } else if (state.control->opcode() == IrOpcode::kEnd) {
        // End block is just a dummy, no effect needed.
        DCHECK_EQ(BasicBlock::kNone, block->control());
        DCHECK_EQ(1u, block->size());
        effect = nullptr;
      } else {
        // If all the predecessors have the same effect, we can use it as our
        // current effect.
        for (size_t i = 0; i < block->PredecessorCount(); ++i) {
          Node* block_effect =
              block_effect_mask[block->PredecessorAt(i)->rpo_number()].effect();
          if (!effect) effect = block_effect;
          if (block_effect != effect) {
            effect = nullptr;
            break;
          }
        }
        // Otherwise, build an effect phi.
        if (effect == nullptr) {
          // We should not have to build new effect phis for this particular
          // pass.
          CHECK(false);
          DCHECK_NE(IrOpcode::kIfException, state.control->opcode());
          // The input blocks do not have the same effect. We have
          // to create an effect phi node.
          inputs_buffer.clear();
          inputs_buffer.resize(block->PredecessorCount(), jsgraph()->Dead());
          inputs_buffer.push_back(state.control);
          effect = graph()->NewNode(
              common()->EffectPhi(static_cast<int>(block->PredecessorCount())),
              static_cast<int>(inputs_buffer.size()), &(inputs_buffer.front()));
          InsertNode(&position, effect);
          // For loops, we update the effect phi node later to break cycles.
          if (state.control->opcode() == IrOpcode::kLoop) {
            pending_effect_phis.push_back(PendingEffectPhi(effect, block));
          } else {
            UpdateEffectPhi(effect, block, &block_effect_mask, jsgraph());
          }
        } else if (state.control->opcode() == IrOpcode::kIfException) {
          // The IfException is connected into the effect chain, so we need
          // to update the effect here.
          NodeProperties::ReplaceEffectInput(state.control, effect);
          effect = state.control;
        }
      }
    }

    // Fixup the Terminate node.
    if (terminate != nullptr) {
      NodeProperties::ReplaceEffectInput(terminate, effect);
    }

    UpdateMaskAtBlockStart(&block_effect_mask, &position, &state,
                           &inputs_buffer);

    // Process the ordinary instructions.
    while (!position.AtEnd()) {
      ProcessNode(&position, &state);
    }

    switch (block->control()) {
      case BasicBlock::kGoto:
      case BasicBlock::kNone:
        break;

      case BasicBlock::kCall:
      case BasicBlock::kTailCall:
      case BasicBlock::kSwitch:
      case BasicBlock::kReturn:
      case BasicBlock::kDeoptimize:
      case BasicBlock::kThrow:
      case BasicBlock::kBranch:
        // ProcessControlNode(&position, &state);
        break;
    }

    // Store the effect, control and frame state for later use.
    block_effect_mask[block->rpo_number()].set_effect(effect);
    block_effect_mask[block->rpo_number()].set_mask(effect);
    // TODO(jarin) Store mask.
  }

  // Update the incoming edges of the effect phis that could not be processed
  // during the first pass (because they could have incoming back edges).
  for (const PendingEffectPhi& pending_effect_phi : pending_effect_phis) {
    UpdateEffectPhi(pending_effect_phi.effect_phi, pending_effect_phi.block,
                    &block_effect_mask, jsgraph());
  }
}

// namespace {
//
// Node* LastControlDependency(Node* node) {
//   while (true) {
//     if (node->opcode() == IrOpcode::kStart) return node;
//     if (node->op()->ControlInputCount() >= 1) {
//       DCHECK_EQ(1, node->op()->ControlInputCount());
//       return NodeProperties::GetControlInput(node);
//     }
//     node = NodeProperties::GetEffectInput(node);
//   }
// }
//
// bool IsSafeDeoptReason(Node* node) {
//   DeoptimizeParameters param = DeoptimizeParametersOf(node->op());
//   switch (param.reason()) {
//     case DeoptimizeReason::kOverflow:
//     case DeoptimizeReason::kDivisionByZero:
//       return true;
//     default:
//       return false;
//   }
// }
//
// bool IsSafeCondition(Node* condition) {
//   if (condition->opcode() == IrOpcode::kUint64LessThan ||
//       condition->opcode() == IrOpcode::kUint32LessThan) {
//     if (NodeProperties::GetValueInput(condition, 1)->opcode() ==
//         IrOpcode::kLoadStackPointer) {
//       return true;
//     }
//   }
//   return false;
// }
//
// // Bit for propagating the mask bit through returns.
// intptr_t global_bit = 1;
//
// }  // namespace
//
// MaskingReducer::MaskingReducer(Editor* editor, JSGraph* js_graph,
//                                Handle<SharedFunctionInfo> shared_info,
//                                Zone* zone)
//     : AdvancedReducer(editor),
//       jsgraph_(js_graph),
//       dead_(js_graph->Dead()),
//       replacement_placeholder_(graph()->NewNode(common()->Dead())),
//       global_bit_address_(js_graph->ExternalConstant(ExternalReference(
//           reinterpret_cast<Address>(&global_bit), js_graph->isolate()))),
//       mask_(zone),
//       shared_info_(shared_info) {}
//
// Reduction MaskingReducer::ReduceLoad(Node* node) {
//   Node* old_mask_bit = mask_.Get(node);
//   if (old_mask_bit) return Changed(node);
//
//   Node* mask_bit = mask_.Get(NodeProperties::GetEffectInput(node));
//   if (!mask_bit) return Changed(node);
//
//   MaskLoad(node, mask_bit);
//
//   mask_.Set(node, mask_bit);
//   return Changed(node);
// }
//
// Reduction MaskingReducer::ApplyFalseBranchMask(Node* node, Node* mask,
//                                                Node* condition) {
//   if (machine()->Is64()) {
//     condition = graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
//   }
//
//   mask = graph()->NewNode(
//       machine()->WordAnd(), mask,
//       graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(1),
//                        condition));
//
//   mask_.Set(node, mask);
//   return Changed(node);
// }
//
// Reduction MaskingReducer::ApplyTrueBranchMask(Node* node, Node* mask,
//                                               Node* condition) {
//   if (machine()->Is64()) {
//     condition = graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
//   }
//
//   mask = graph()->NewNode(
//       machine()->WordAnd(), mask,
//       graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(1),
//                        condition));
//
//   mask_.Set(node, mask);
//   return Changed(node);
// }
//
// Reduction MaskingReducer::ReduceDeoptimizeIf(Node* node) {
//   if (mask_.Get(node)) return Changed(node);
//   Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
//   if (!mask) return NoChange();
//
//   if (IsSafeDeoptReason(node)) return NoChange();
//   Node* condition = NodeProperties::GetValueInput(node, 0);
//   return ApplyFalseBranchMask(node, mask, condition);
// }
//
// Reduction MaskingReducer::ReduceDeoptimizeUnless(Node* node) {
//   if (mask_.Get(node)) return Changed(node);
//   Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
//   if (!mask) return NoChange();
//
//   if (IsSafeDeoptReason(node)) return NoChange();
//   Node* condition = NodeProperties::GetValueInput(node, 0);
//   return ApplyTrueBranchMask(node, mask, condition);
// }
//
// void MaskingReducer::MaskLoad(Node* load, Node* bit) {
//   DCHECK_EQ(IrOpcode::kLoad, load->opcode());
//   LoadRepresentation repr = LoadRepresentationOf(load->op());
//   if (repr == MachineType::TaggedPointer()) return;
//   if (NodeProperties::GetValueInput(load, 0)->opcode() ==
//       IrOpcode::kExternalConstant) {
//     return;
//   }
//   Node* mask =
//       graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(0),
//       bit);
//   if (repr.representation() == MachineType::PointerRepresentation()) {
//     ReplaceWithValue(load, replacement_placeholder_, load);
//     Node* masked_result = graph()->NewNode(machine()->WordAnd(), load, mask);
//     ReplaceWithValue(replacement_placeholder_, masked_result);
//   } else if (repr.IsTagged()) {
//     ReplaceWithValue(load, replacement_placeholder_,
//     replacement_placeholder_); Node* effect = load; Node* control =
//     NodeProperties::GetControlInput(load); Node* value = load; value = effect
//     = graph()->NewNode(machine()->BitcastTaggedToWord(), value,
//                                       effect, control);
//     value = graph()->NewNode(machine()->WordAnd(), value, mask);
//     value = effect = graph()->NewNode(machine()->BitcastWordToTagged(),
//     value,
//                                       effect, control);
//     ReplaceWithValue(replacement_placeholder_, value, effect);
//   } else {
//     // TODO(jarin) Handle the word case separately, let only float64 case go
//     // through here.
//     Node* address = NodeProperties::GetValueInput(load, 0);
//     address = graph()->NewNode(machine()->WordAnd(), address, mask);
//     NodeProperties::ReplaceValueInput(load, address, 0);
//   }
// }
//
// void MaskingReducer::MaskCall(Node* call, Node* bit) {
//   DCHECK_EQ(IrOpcode::kCall, call->opcode());
//   const CallDescriptor* descriptor = CallDescriptorOf(call->op());
//   if (descriptor->kind() != CallDescriptor::kCallJSFunction) return;
//   Node* mask =
//       graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(0),
//       bit);
//   Node* target = NodeProperties::GetValueInput(call, 0);
//   target = graph()->NewNode(machine()->WordAnd(), target, mask);
//   NodeProperties::ReplaceValueInput(call, target, 0);
// }
//
// void MaskingReducer::MaskReturn(Node* node, Node* bit) {
//   DCHECK_EQ(IrOpcode::kReturn, node->opcode());
//   Node* effect = NodeProperties::GetEffectInput(node);
//   Node* control = NodeProperties::GetControlInput(node);
//   effect = graph()->NewNode(
//       machine()->Store(StoreRepresentation(MachineType::PointerRepresentation(),
//                                            kNoWriteBarrier)),
//       global_bit_address_, jsgraph()->IntPtrConstant(0), bit, effect,
//       control);
//   NodeProperties::ReplaceEffectInput(node, effect);
// }
//
// Reduction MaskingReducer::ReduceEffectPhi(Node* node) {
//   DCHECK_EQ(IrOpcode::kEffectPhi, node->opcode());
//   int effect_input_count = node->op()->EffectInputCount();
//   Node* control = NodeProperties::GetControlInput(node);
//   Node* old_mask = mask_.Get(node);
//
//   // For normal merges, we need all predecessors processed, for loops
//   // we only need the loop entry predecessor, i.e., predecessor 0.
//   Node* effect_input = NodeProperties::GetEffectInput(node, 0);
//   if (!mask_.Get(effect_input)) return NoChange();
//
//   if (control->opcode() != IrOpcode::kLoop) {
//     for (int i = 1; i < effect_input_count; ++i) {
//       if (!mask_.Get(NodeProperties::GetEffectInput(node, i))) {
//         return NoChange();
//       }
//     }
//   }
//
//   // Merge the bits along all incoming paths.
//   std::vector<Node*> inputs;
//   inputs.reserve(effect_input_count + 1);
//   for (int i = 0; i < effect_input_count; ++i) {
//     Node* predecessor = mask_.Get(NodeProperties::GetEffectInput(node, i));
//     if (!predecessor) {
//       DCHECK_EQ(IrOpcode::kLoop, control->opcode());
//       DCHECK_EQ(1, i);
//       predecessor = dead();
//     }
//     if (old_mask) NodeProperties::ReplaceValueInput(old_mask, predecessor,
//     i); inputs.push_back(predecessor);
//   }
//   if (!old_mask) {
//     inputs.push_back(control);
//     Node* mask = graph()->NewNode(
//         common()->Phi(MachineType::PointerRepresentation(),
//         effect_input_count), effect_input_count + 1, &inputs.front());
//     mask_.Set(node, mask);
//     return Changed(node);
//   }
//   return NoChange();
// }
//
// Reduction MaskingReducer::ReduceStart(Node* start) {
//   DCHECK_EQ(IrOpcode::kStart, start->opcode());
//   Node* old_mask = mask_.Get(start);
//   if (!old_mask) {
//     Node* initial_mask = jsgraph()->IntPtrConstant(1);
//     mask_.Set(start, initial_mask);
//     return Changed(start);
//   }
//   return NoChange();
// }
//
// bool MaskingReducer::TryGetNewBranchCondition(Node* node, Node** condition,
//                                               bool* is_true_branch) {
//   DCHECK_EQ(1, node->op()->EffectInputCount());
//   if (node->op()->ControlInputCount() == 0) return false;
//   if (node->opcode() == IrOpcode::kDeoptimizeIf) {
//     if (IsSafeDeoptReason(node)) return false;
//     *is_true_branch = false;
//     *condition = NodeProperties::GetValueInput(node, 0);
//     return true;
//   }
//   if (node->opcode() == IrOpcode::kDeoptimizeUnless) {
//     if (IsSafeDeoptReason(node)) return false;
//     *is_true_branch = true;
//     *condition = NodeProperties::GetValueInput(node, 0);
//     return true;
//   }
//   Node* control = NodeProperties::GetControlInput(node);
//   if (control == LastControlDependency(NodeProperties::GetEffectInput(node)))
//     return false;
//   switch (control->opcode()) {
//     case IrOpcode::kIfTrue:
//       *is_true_branch = true;
//       *condition = NodeProperties::GetValueInput(
//           NodeProperties::GetControlInput(control), 0);
//       if (IsSafeCondition(*condition)) return false;
//       return true;
//     case IrOpcode::kIfFalse:
//       *is_true_branch = false;
//       *condition = NodeProperties::GetValueInput(
//           NodeProperties::GetControlInput(control), 0);
//       if (IsSafeCondition(*condition)) return false;
//       return true;
//     default:
//       return false;
//   }
// }
//
// CommonOperatorBuilder* MaskingReducer::common() const {
//   return jsgraph()->common();
// }
// MachineOperatorBuilder* MaskingReducer::machine() const {
//   return jsgraph()->machine();
// }
//
// Graph* MaskingReducer::graph() const { return jsgraph()->graph(); }
//
// Reduction MaskingReducer::Reduce(Node* node) {
//   switch (node->opcode()) {
//     case IrOpcode::kStart:
//       return ReduceStart(node);
//     case IrOpcode::kLoad:
//       return ReduceLoad(node);
//     case IrOpcode::kEffectPhi:
//       return ReduceEffectPhi(node);
//     case IrOpcode::kDeoptimizeIf:
//       return ReduceDeoptimizeIf(node);
//     case IrOpcode::kDeoptimizeUnless:
//       return ReduceDeoptimizeUnless(node);
//     default:
//       break;
//   }
//
//   int effect_input_count = node->op()->EffectInputCount();
//   if (effect_input_count == 0) {
//     return NoChange();
//   }
//
//   for (int i = 0; i < effect_input_count; ++i) {
//     Node* effect_input = NodeProperties::GetEffectInput(node, i);
//     if (!mask_.Get(effect_input)) {
//       return NoChange();
//     }
//   }
//
//   Node* old_mask = mask_.Get(node);
//   if (old_mask) {
//     // TODO(tebbi): This should really return NoChange(), but GraphReducer
//     has a
//     // bug where re-visitations are forgotten when new inputs were added and
//     the
//     // second visit returns NoChange(). At the moment, we break re-visitation
//     // cycles at EffectPhi nodes, which don't suffer from this problem.
//     return Changed(node);
//   }
//
//   DCHECK_EQ(1, effect_input_count);
//   Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
//   {
//     Node* condition;
//     bool is_true_branch;
//     if (TryGetNewBranchCondition(node, &condition, &is_true_branch)) {
//       // PrintF("on %i branch of ", is_true_branch);
//       // node->Print();
//
//       if (machine()->Is64()) {
//         condition =
//             graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
//       }
//
//       if (is_true_branch) {
//         mask = graph()->NewNode(machine()->WordAnd(), mask, condition);
//       } else {
//         mask = graph()->NewNode(
//             machine()->WordAnd(), mask,
//             graph()->NewNode(machine()->IntSub(),
//             jsgraph()->IntPtrConstant(1),
//                              condition));
//       }
//     }
//   }
//
//   switch (node->opcode()) {
//     case IrOpcode::kCall: {
//       MaskCall(node, mask);
//       Node* control =
//           node->op()->ControlOutputCount() > 0
//               ? NodeProperties::FindSuccessfulControlProjection(node)
//               : graph()->start();
//       Node* effect;
//       Node* new_mask = effect = graph()->NewNode(
//           machine()->Load(MachineType::IntPtr()), global_bit_address_,
//           jsgraph()->IntPtrConstant(0), node, control);
//       mask_.Set(new_mask, new_mask);
//       for (Edge edge : node->use_edges()) {
//         Node* const user = edge.from();
//         DCHECK(!user->IsDead());
//         if (user->opcode() == IrOpcode::kIfException) {
//           mask_.Set(user, mask);
//           Revisit(user);
//         } else if (NodeProperties::IsEffectEdge(edge) && user != effect) {
//           edge.UpdateTo(effect);
//           Revisit(user);
//         }
//       }
//       NodeProperties::ReplaceEffectInput(new_mask, node);
//       mask = new_mask;
//       break;
//     }
//     case IrOpcode::kReturn:
//       MaskReturn(node, mask);
//     default:
//       break;
//   }
//   mask_.Set(node, mask);
//   return Changed(node);
// }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
