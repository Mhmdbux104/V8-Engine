// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/fast-for-in-lowering.h"

#include "src/compiler/access-builder.h"
#include "src/compiler/js-graph.h"
#include "src/compiler/simplified-operator.h"

namespace v8 {
namespace internal {
namespace compiler {

Reduction FastForInLowering::Reduce(Node* node) {
  switch (node->opcode()) {
    case IrOpcode::kFastForInKey:
      return ReduceFastForInKey(node);
    case IrOpcode::kFastForInValue:
      return ReduceFastForInValue(node);
    default:
      break;
  }
  return NoChange();
}

Reduction FastForInLowering::ReduceFastForInKey(Node* node) {
  DCHECK_EQ(IrOpcode::kFastForInKey, node->opcode());
  Node* receiver_map = NodeProperties::GetValueInput(node, 1);
  Node* index = NodeProperties::GetValueInput(node, 2);
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);

  // We know that the {index} is in Unsigned32 range here, otherwise executing
  // the FastForInKey wouldn't be valid. Unfortunately due to OSR and generators
  // this is not always reflected in the types, hence we might need to rename
  // the {index} here.
  if (!NodeProperties::GetType(index)->Is(Type::Unsigned32())) {
    index = graph()->NewNode(common()->TypeGuard(Type::Unsigned32()), index,
                             control);
  }

  // Load the enum cache from the {receiver_map}.
  Node* receiver_descriptors = effect = graph()->NewNode(
      simplified()->LoadField(AccessBuilder::ForMapDescriptors()), receiver_map,
      effect, control);
  Node* receiver_enum_cache_bridge = effect =
      graph()->NewNode(simplified()->LoadField(
                           AccessBuilder::ForDescriptorArrayEnumCacheBridge()),
                       receiver_descriptors, effect, control);
  Node* receiver_enum_cache = effect = graph()->NewNode(
      simplified()->LoadField(
          AccessBuilder::ForDescriptorArrayEnumCacheBridgeCache()),
      receiver_enum_cache_bridge, effect, control);

  // Load the actual key, which is known to be an InternalizedString now,
  // from the {receiver}s enum cache.
  Node* value = effect = graph()->NewNode(
      simplified()->LoadElement(
          AccessBuilder::ForDescriptorArrayEnumCacheBridgeCacheElement()),
      receiver_enum_cache, index, effect, control);

  ReplaceWithValue(node, value, effect, control);
  return Replace(value);
}

Reduction FastForInLowering::ReduceFastForInValue(Node* node) {
  DCHECK_EQ(IrOpcode::kFastForInValue, node->opcode());
  Node* receiver = NodeProperties::GetValueInput(node, 0);
  Node* receiver_map = NodeProperties::GetValueInput(node, 1);
  Node* index = NodeProperties::GetValueInput(node, 2);
  Node* effect = NodeProperties::GetEffectInput(node);
  Node* control = NodeProperties::GetControlInput(node);

  // We know that the {index} is in Unsigned32 range here, otherwise executing
  // the FastForInKey wouldn't be valid. Unfortunately due to OSR and generators
  // this is not always reflected in the types, hence we might need to rename
  // the {index} here.
  if (!NodeProperties::GetType(index)->Is(Type::Unsigned32())) {
    index = graph()->NewNode(common()->TypeGuard(Type::Unsigned32()), index,
                             control);
  }

  // Load the enum indices cache from the {receiver_map}.
  Node* receiver_descriptors = effect = graph()->NewNode(
      simplified()->LoadField(AccessBuilder::ForMapDescriptors()), receiver_map,
      effect, control);
  Node* receiver_enum_cache_bridge = effect =
      graph()->NewNode(simplified()->LoadField(
                           AccessBuilder::ForDescriptorArrayEnumCacheBridge()),
                       receiver_descriptors, effect, control);
  Node* receiver_enum_cache = effect = graph()->NewNode(
      simplified()->LoadField(
          AccessBuilder::ForDescriptorArrayEnumCacheBridgeIndicesCache()),
      receiver_enum_cache_bridge, effect, control);

  // TODO(turbofan): Remove this check once the constant field tracking is on
  // and shipping, since then we will always have a proper enum indices cache.
  receiver_enum_cache = effect = graph()->NewNode(
      simplified()->CheckHeapObject(), receiver_enum_cache, effect, control);

  // Load the next property index from the {receiver}s enum indices cache.
  index = effect = graph()->NewNode(
      simplified()->LoadElement(
          AccessBuilder::
              ForDescriptorArrayEnumCacheBridgeIndicesCacheElement()),
      receiver_enum_cache, index, effect, control);

  // Load the actual property value from the {receiver}.
  Node* value = effect = graph()->NewNode(simplified()->LoadFieldByIndex(),
                                          receiver, index, effect, control);

  ReplaceWithValue(node, value, effect, control);
  return Replace(value);
}

Graph* FastForInLowering::graph() const { return jsgraph()->graph(); }

CommonOperatorBuilder* FastForInLowering::common() const {
  return jsgraph()->common();
}

SimplifiedOperatorBuilder* FastForInLowering::simplified() const {
  return jsgraph()->simplified();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
