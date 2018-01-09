// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/masking-reducer.h"

#include "src/compiler/js-graph.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node-aux-data.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

Node* LastControlDependency(Node* node) {
  while (true) {
    if (node->opcode() == IrOpcode::kStart) return node;
    if (node->op()->ControlInputCount() >= 1) {
      DCHECK_EQ(1, node->op()->ControlInputCount());
      return NodeProperties::GetControlInput(node);
    }
    node = NodeProperties::GetEffectInput(node);
  }
}

bool IsSafeDeoptReason(Node* node) {
  DeoptimizeParameters param = DeoptimizeParametersOf(node->op());
  switch (param.reason()) {
    case DeoptimizeReason::kOverflow:
    case DeoptimizeReason::kDivisionByZero:
      return true;
    default:
      return false;
  }
}

bool IsSafeCondition(Node* condition) {
  if (condition->opcode() == IrOpcode::kUint64LessThan ||
      condition->opcode() == IrOpcode::kUint32LessThan) {
    if (NodeProperties::GetValueInput(condition, 1)->opcode() ==
        IrOpcode::kLoadStackPointer) {
      return true;
    }
  }
  return false;
}

// Bit for propagating the mask bit through returns.
intptr_t global_bit = 1;

}  // namespace

MaskingReducer::MaskingReducer(Editor* editor, JSGraph* js_graph,
                               Handle<SharedFunctionInfo> shared_info,
                               Zone* zone)
    : AdvancedReducer(editor),
      jsgraph_(js_graph),
      dead_(js_graph->Dead()),
      replacement_placeholder_(graph()->NewNode(common()->Dead())),
      global_bit_address_(js_graph->ExternalConstant(ExternalReference(
          reinterpret_cast<Address>(&global_bit), js_graph->isolate()))),
      mask_(zone),
      shared_info_(shared_info) {}

Reduction MaskingReducer::ReduceLoad(Node* node) {
  Node* old_mask_bit = mask_.Get(node);
  if (old_mask_bit) return Changed(node);

  Node* mask_bit = mask_.Get(NodeProperties::GetEffectInput(node));
  if (!mask_bit) return Changed(node);

  MaskLoad(node, mask_bit);

  mask_.Set(node, mask_bit);
  return Changed(node);
}

Reduction MaskingReducer::ApplyFalseBranchMask(Node* node, Node* mask,
                                               Node* condition) {
  if (machine()->Is64()) {
    condition = graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
  }

  mask = graph()->NewNode(
      machine()->WordAnd(), mask,
      graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(1),
                       condition));

  mask_.Set(node, mask);
  return Changed(node);
}

Reduction MaskingReducer::ApplyTrueBranchMask(Node* node, Node* mask,
                                              Node* condition) {
  if (machine()->Is64()) {
    condition = graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
  }

  mask = graph()->NewNode(
      machine()->WordAnd(), mask,
      graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(1),
                       condition));

  mask_.Set(node, mask);
  return Changed(node);
}

Reduction MaskingReducer::ReduceDeoptimizeIf(Node* node) {
  if (mask_.Get(node)) return Changed(node);
  Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
  if (!mask) return NoChange();

  if (IsSafeDeoptReason(node)) return NoChange();
  Node* condition = NodeProperties::GetValueInput(node, 0);
  return ApplyFalseBranchMask(node, mask, condition);
}

Reduction MaskingReducer::ReduceDeoptimizeUnless(Node* node) {
  if (mask_.Get(node)) return Changed(node);
  Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
  if (!mask) return NoChange();

  if (IsSafeDeoptReason(node)) return NoChange();
  Node* condition = NodeProperties::GetValueInput(node, 0);
  return ApplyTrueBranchMask(node, mask, condition);
}

void MaskingReducer::MaskLoad(Node* load, Node* bit) {
  DCHECK_EQ(IrOpcode::kLoad, load->opcode());
  LoadRepresentation repr = LoadRepresentationOf(load->op());
  if (repr == MachineType::TaggedPointer()) return;
  if (NodeProperties::GetValueInput(load, 0)->opcode() ==
      IrOpcode::kExternalConstant) {
    return;
  }
  Node* mask =
      graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(0), bit);
  if (repr.representation() == MachineType::PointerRepresentation()) {
    ReplaceWithValue(load, replacement_placeholder_, load);
    Node* masked_result = graph()->NewNode(machine()->WordAnd(), load, mask);
    ReplaceWithValue(replacement_placeholder_, masked_result);
  } else if (repr.IsTagged()) {
    ReplaceWithValue(load, replacement_placeholder_, replacement_placeholder_);
    Node* effect = load;
    Node* control = NodeProperties::GetControlInput(load);
    Node* value = load;
    value = effect = graph()->NewNode(machine()->BitcastTaggedToWord(), value,
                                      effect, control);
    value = graph()->NewNode(machine()->WordAnd(), value, mask);
    value = effect = graph()->NewNode(machine()->BitcastWordToTagged(), value,
                                      effect, control);
    ReplaceWithValue(replacement_placeholder_, value, effect);
  } else {
    // TODO(jarin) Handle the word case separately, let only float64 case go
    // through here.
    Node* address = NodeProperties::GetValueInput(load, 0);
    address = graph()->NewNode(machine()->WordAnd(), address, mask);
    NodeProperties::ReplaceValueInput(load, address, 0);
  }
}

void MaskingReducer::MaskCall(Node* call, Node* bit) {
  DCHECK_EQ(IrOpcode::kCall, call->opcode());
  const CallDescriptor* descriptor = CallDescriptorOf(call->op());
  if (descriptor->kind() != CallDescriptor::kCallJSFunction) return;
  Node* mask =
      graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(0), bit);
  Node* target = NodeProperties::GetValueInput(call, 0);
  target = graph()->NewNode(machine()->WordAnd(), target, mask);
  NodeProperties::ReplaceValueInput(call, target, 0);
}

void MaskingReducer::MaskReturn(Node* node, Node* bit) {
  DCHECK_EQ(IrOpcode::kReturn, node->opcode());
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);
  effect = graph()->NewNode(
      machine()->Store(StoreRepresentation(MachineType::PointerRepresentation(),
                                           kNoWriteBarrier)),
      global_bit_address_, jsgraph()->IntPtrConstant(0), bit, effect, control);
  NodeProperties::ReplaceEffectInput(node, effect);
}

Reduction MaskingReducer::ReduceEffectPhi(Node* node) {
  DCHECK_EQ(IrOpcode::kEffectPhi, node->opcode());
  int effect_input_count = node->op()->EffectInputCount();
  Node* control = NodeProperties::GetControlInput(node);
  Node* old_mask = mask_.Get(node);

  // For normal merges, we need all predecessors processed, for loops
  // we only need the loop entry predecessor, i.e., predecessor 0.
  Node* effect_input = NodeProperties::GetEffectInput(node, 0);
  if (!mask_.Get(effect_input)) return NoChange();

  if (control->opcode() != IrOpcode::kLoop) {
    for (int i = 1; i < effect_input_count; ++i) {
      if (!mask_.Get(NodeProperties::GetEffectInput(node, i))) {
        return NoChange();
      }
    }
  }

  // Merge the bits along all incoming paths.
  std::vector<Node*> inputs;
  inputs.reserve(effect_input_count + 1);
  for (int i = 0; i < effect_input_count; ++i) {
    Node* predecessor = mask_.Get(NodeProperties::GetEffectInput(node, i));
    if (!predecessor) {
      DCHECK_EQ(IrOpcode::kLoop, control->opcode());
      DCHECK_EQ(1, i);
      predecessor = dead();
    }
    if (old_mask) NodeProperties::ReplaceValueInput(old_mask, predecessor, i);
    inputs.push_back(predecessor);
  }
  if (!old_mask) {
    inputs.push_back(control);
    Node* mask = graph()->NewNode(
        common()->Phi(MachineType::PointerRepresentation(), effect_input_count),
        effect_input_count + 1, &inputs.front());
    mask_.Set(node, mask);
    return Changed(node);
  }
  return NoChange();
}

Reduction MaskingReducer::ReduceStart(Node* start) {
  DCHECK_EQ(IrOpcode::kStart, start->opcode());
  Node* old_mask = mask_.Get(start);
  if (!old_mask) {
    Node* initial_mask = jsgraph()->IntPtrConstant(1);
    mask_.Set(start, initial_mask);
    return Changed(start);
  }
  return NoChange();
}

bool MaskingReducer::TryGetNewBranchCondition(Node* node, Node** condition,
                                              bool* is_true_branch) {
  DCHECK_EQ(1, node->op()->EffectInputCount());
  if (node->op()->ControlInputCount() == 0) return false;
  if (node->opcode() == IrOpcode::kDeoptimizeIf) {
    if (IsSafeDeoptReason(node)) return false;
    *is_true_branch = false;
    *condition = NodeProperties::GetValueInput(node, 0);
    return true;
  }
  if (node->opcode() == IrOpcode::kDeoptimizeUnless) {
    if (IsSafeDeoptReason(node)) return false;
    *is_true_branch = true;
    *condition = NodeProperties::GetValueInput(node, 0);
    return true;
  }
  Node* control = NodeProperties::GetControlInput(node);
  if (control == LastControlDependency(NodeProperties::GetEffectInput(node)))
    return false;
  switch (control->opcode()) {
    case IrOpcode::kIfTrue:
      *is_true_branch = true;
      *condition = NodeProperties::GetValueInput(
          NodeProperties::GetControlInput(control), 0);
      if (IsSafeCondition(*condition)) return false;
      return true;
    case IrOpcode::kIfFalse:
      *is_true_branch = false;
      *condition = NodeProperties::GetValueInput(
          NodeProperties::GetControlInput(control), 0);
      if (IsSafeCondition(*condition)) return false;
      return true;
    default:
      return false;
  }
}

CommonOperatorBuilder* MaskingReducer::common() const {
  return jsgraph()->common();
}
MachineOperatorBuilder* MaskingReducer::machine() const {
  return jsgraph()->machine();
}

Graph* MaskingReducer::graph() const { return jsgraph()->graph(); }

Reduction MaskingReducer::Reduce(Node* node) {
  switch (node->opcode()) {
    case IrOpcode::kStart:
      return ReduceStart(node);
    case IrOpcode::kLoad:
      return ReduceLoad(node);
    case IrOpcode::kEffectPhi:
      return ReduceEffectPhi(node);
    case IrOpcode::kDeoptimizeIf:
      return ReduceDeoptimizeIf(node);
    case IrOpcode::kDeoptimizeUnless:
      return ReduceDeoptimizeUnless(node);
    default:
      break;
  }

  int effect_input_count = node->op()->EffectInputCount();
  if (effect_input_count == 0) {
    return NoChange();
  }

  for (int i = 0; i < effect_input_count; ++i) {
    Node* effect_input = NodeProperties::GetEffectInput(node, i);
    if (!mask_.Get(effect_input)) {
      return NoChange();
    }
  }

  Node* old_mask = mask_.Get(node);
  if (old_mask) {
    // TODO(tebbi): This should really return NoChange(), but GraphReducer has a
    // bug where re-visitations are forgotten when new inputs were added and the
    // second visit returns NoChange(). At the moment, we break re-visitation
    // cycles at EffectPhi nodes, which don't suffer from this problem.
    return Changed(node);
  }

  DCHECK_EQ(1, effect_input_count);
  Node* mask = mask_.Get(NodeProperties::GetEffectInput(node));
  {
    Node* condition;
    bool is_true_branch;
    if (TryGetNewBranchCondition(node, &condition, &is_true_branch)) {
      // PrintF("on %i branch of ", is_true_branch);
      // node->Print();

      if (machine()->Is64()) {
        condition =
            graph()->NewNode(machine()->ChangeInt32ToInt64(), condition);
      }

      if (is_true_branch) {
        mask = graph()->NewNode(machine()->WordAnd(), mask, condition);
      } else {
        mask = graph()->NewNode(
            machine()->WordAnd(), mask,
            graph()->NewNode(machine()->IntSub(), jsgraph()->IntPtrConstant(1),
                             condition));
      }
    }
  }

  switch (node->opcode()) {
    case IrOpcode::kCall: {
      MaskCall(node, mask);
      Node* control =
          node->op()->ControlOutputCount() > 0
              ? NodeProperties::FindSuccessfulControlProjection(node)
              : graph()->start();
      Node* effect;
      Node* new_mask = effect = graph()->NewNode(
          machine()->Load(MachineType::IntPtr()), global_bit_address_,
          jsgraph()->IntPtrConstant(0), node, control);
      mask_.Set(new_mask, new_mask);
      for (Edge edge : node->use_edges()) {
        Node* const user = edge.from();
        DCHECK(!user->IsDead());
        if (user->opcode() == IrOpcode::kIfException) {
          mask_.Set(user, mask);
          Revisit(user);
        } else if (NodeProperties::IsEffectEdge(edge) && user != effect) {
          edge.UpdateTo(effect);
          Revisit(user);
        }
      }
      NodeProperties::ReplaceEffectInput(new_mask, node);
      mask = new_mask;
      break;
    }
    case IrOpcode::kReturn:
      MaskReturn(node, mask);
    default:
      break;
  }
  mask_.Set(node, mask);
  return Changed(node);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
