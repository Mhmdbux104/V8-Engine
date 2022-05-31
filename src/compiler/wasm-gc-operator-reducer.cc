// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/wasm-gc-operator-reducer.h"

#include "src/compiler/node-properties.h"
#include "src/compiler/simplified-operator.h"
#include "src/wasm/wasm-subtyping.h"

namespace v8 {
namespace internal {
namespace compiler {

WasmGCOperatorReducer::WasmGCOperatorReducer(Editor* editor,
                                             MachineGraph* mcgraph,
                                             const wasm::WasmModule* module)
    : AdvancedReducer(editor),
      mcgraph_(mcgraph),
      gasm_(mcgraph, mcgraph->zone()),
      module_(module) {}

Reduction WasmGCOperatorReducer::Reduce(Node* node) {
  switch (node->opcode()) {
    case IrOpcode::kAssertNotNull:
      return ReduceAssertNotNull(node);
    case IrOpcode::kIsNull:
      return ReduceIsNull(node);
    case IrOpcode::kWasmTypeCheck:
      return ReduceWasmTypeCheck(node);
    case IrOpcode::kWasmTypeCast:
      return ReduceWasmTypeCast(node);
    default:
      return NoChange();
  }
}

Reduction WasmGCOperatorReducer::ReplaceAndRemove(Node* node, Node* value,
                                                  Node* effect, Node* control) {
  ReplaceWithValue(node, value, effect, control);
  for (int i = 0; i < node->InputCount(); i++) {
    node->ReplaceInput(i, dead());
  }
  return Changed(node);
}

namespace {
bool InDeadBranch(Node* node) {
  return node->opcode() == IrOpcode::kDead ||
         NodeProperties::GetType(node).AsWasm().type.is_bottom();
}
}  // namespace

Node* WasmGCOperatorReducer::SetType(Node* node, wasm::ValueType type) {
  NodeProperties::SetType(node, Type::Wasm(type, module_, graph()->zone()));
  return node;
}

Reduction WasmGCOperatorReducer::ReduceAssertNotNull(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kAssertNotNull);
  Node* object = NodeProperties::GetValueInput(node, 0);
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);

  if (InDeadBranch(object)) return NoChange();

  // Optimize the check away if the argument is known to be non-null.
  if (!NodeProperties::GetType(object).AsWasm().type.is_nullable()) {
    return ReplaceAndRemove(node, object, effect, control);
  }

  return NoChange();
}

Reduction WasmGCOperatorReducer::ReduceIsNull(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kIsNull);
  Node* object = NodeProperties::GetValueInput(node, 0);

  if (InDeadBranch(object)) return NoChange();

  // Optimize the check away if the argument is known to be non-null.
  if (!NodeProperties::GetType(object).AsWasm().type.is_nullable()) {
    return ReplaceAndRemove(node, gasm_.Int32Constant(0), dead(), dead());
  }

  // Optimize the check away if the argument is known to be null.
  if (object->opcode() == IrOpcode::kNull) {
    return ReplaceAndRemove(node, gasm_.Int32Constant(1), dead(), dead());
  }

  return NoChange();
}

Reduction WasmGCOperatorReducer::ReduceWasmTypeCast(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kWasmTypeCast);
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);
  Node* object = NodeProperties::GetValueInput(node, 0);
  Node* rtt = NodeProperties::GetValueInput(node, 1);

  if (InDeadBranch(object) || InDeadBranch(rtt)) return NoChange();

  wasm::TypeInModule object_type = NodeProperties::GetType(object).AsWasm();
  wasm::TypeInModule rtt_type = NodeProperties::GetType(rtt).AsWasm();

  if (object_type.type.is_bottom()) return NoChange();

  if (wasm::IsHeapSubtypeOf(object_type.type.heap_type(),
                            wasm::HeapType(rtt_type.type.ref_index()),
                            object_type.module, rtt_type.module)) {
    // Type cast will always succeed. Remove it.
    return ReplaceAndRemove(node, object, effect, control);
  }

  if (wasm::HeapTypesUnrelated(object_type.type.heap_type(),
                               wasm::HeapType(rtt_type.type.ref_index()),
                               object_type.module, rtt_type.module)) {
    gasm_.InitializeEffectControl(effect, control);
    // A cast between unrelated types can only succeed if the argument is null.
    // Otherwise, it always fails.
    Node* non_trapping_condition = object_type.type.is_nullable()
                                       ? gasm_.IsNull(object)
                                       : gasm_.Int32Constant(0);
    Node* trap =
        gasm_.TrapUnless(SetType(non_trapping_condition, wasm::kWasmI32),
                         TrapId::kTrapIllegalCast);
    // TODO(manoskouk): Improve the type when we have nullref.
    return ReplaceAndRemove(
        node,
        SetType(gasm_.Null(), wasm::ValueType::Ref(rtt_type.type.ref_index(),
                                                   wasm::kNullable)),
        effect, trap);
  }

  // Remove the null check from the cast if able.
  if (!object_type.type.is_nullable() &&
      OpParameter<WasmTypeCheckConfig>(node->op()).object_can_be_null) {
    uint8_t rtt_depth = OpParameter<WasmTypeCheckConfig>(node->op()).rtt_depth;
    NodeProperties::ChangeOp(
        node, gasm_.simplified()->WasmTypeCast({false, rtt_depth}));
    return Changed(node);
  }

  return NoChange();
}

Reduction WasmGCOperatorReducer::ReduceWasmTypeCheck(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kWasmTypeCheck);
  Node* object = NodeProperties::GetValueInput(node, 0);
  Node* rtt = NodeProperties::GetValueInput(node, 1);
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);

  if (InDeadBranch(object) || InDeadBranch(rtt)) return NoChange();

  wasm::TypeInModule object_type = NodeProperties::GetType(object).AsWasm();
  wasm::TypeInModule rtt_type = NodeProperties::GetType(rtt).AsWasm();

  if (wasm::IsHeapSubtypeOf(object_type.type.heap_type(),
                            wasm::HeapType(rtt_type.type.ref_index()),
                            object_type.module, rtt_type.module)) {
    if (object_type.type.is_nullable()) {
      // Type cast will fail only for null.
      return ReplaceAndRemove(node,
                              SetType(gasm_.IsNotNull(object), wasm::kWasmI32),
                              effect, control);
    } else {
      // Type cast will always succeed. Remove it.
      return ReplaceAndRemove(node,
                              SetType(gasm_.Int32Constant(1), wasm::kWasmI32),
                              effect, control);
    }
  }

  if (wasm::HeapTypesUnrelated(object_type.type.heap_type(),
                               wasm::HeapType(rtt_type.type.ref_index()),
                               object_type.module, rtt_type.module)) {
    return ReplaceAndRemove(
        node, SetType(gasm_.Int32Constant(0), wasm::kWasmI32), effect, control);
  }

  // Remove the null check from the typecheck if able.
  if (!object_type.type.is_nullable() &&
      OpParameter<WasmTypeCheckConfig>(node->op()).object_can_be_null) {
    uint8_t rtt_depth = OpParameter<WasmTypeCheckConfig>(node->op()).rtt_depth;
    NodeProperties::ChangeOp(
        node, gasm_.simplified()->WasmTypeCheck({false, rtt_depth}));
    return Changed(node);
  }

  return NoChange();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
