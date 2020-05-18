// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/csa-load-elimination.h"

#include "src/common/ptr-compr-inl.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/simplified-operator.h"

namespace v8 {
namespace internal {
namespace compiler {

Reduction CsaLoadElimination::Reduce(Node* node) {
  if (FLAG_trace_turbo_load_elimination) {
    if (node->op()->EffectInputCount() > 0) {
      PrintF(" visit #%d:%s", node->id(), node->op()->mnemonic());
      if (node->op()->ValueInputCount() > 0) {
        PrintF("(");
        for (int i = 0; i < node->op()->ValueInputCount(); ++i) {
          if (i > 0) PrintF(", ");
          Node* const value = NodeProperties::GetValueInput(node, i);
          PrintF("#%d:%s", value->id(), value->op()->mnemonic());
        }
        PrintF(")");
      }
      PrintF("\n");
      for (int i = 0; i < node->op()->EffectInputCount(); ++i) {
        Node* const effect = NodeProperties::GetEffectInput(node, i);
        if (AbstractState const* const state = node_states_.Get(effect)) {
          PrintF("  state[%i]: #%d:%s\n", i, effect->id(),
                 effect->op()->mnemonic());
          state->Print();
        } else {
          PrintF("  no state[%i]: #%d:%s\n", i, effect->id(),
                 effect->op()->mnemonic());
        }
      }
    }
  }
  switch (node->opcode()) {
    case IrOpcode::kLoadFromObject:
      return ReduceLoadFromObject(node, ObjectAccessOf(node->op()));
    case IrOpcode::kStoreToObject:
      return ReduceStoreToObject(node, ObjectAccessOf(node->op()));
    case IrOpcode::kDebugBreak:
    case IrOpcode::kAbortCSAAssert:
      // Avoid changing optimizations in the presence of debug instructions.
      return PropagateInputState(node);
    case IrOpcode::kCall:
      return ReduceCall(node);
    case IrOpcode::kEffectPhi:
      return ReduceEffectPhi(node);
    case IrOpcode::kDead:
      break;
    case IrOpcode::kStart:
      return ReduceStart(node);
    case IrOpcode::kWord32Equal:
      return ReduceWord32Equal(node);
    default:
      return ReduceOtherNode(node);
  }
  return NoChange();
}

namespace CsaLoadEliminationHelpers {

bool IsCompatible(MachineRepresentation r1, MachineRepresentation r2) {
  if (r1 == r2) return true;
  return IsAnyTagged(r1) && IsAnyTagged(r2);
}

bool ObjectMayAlias(Node* a, Node* b) {
  if (a != b) {
    if (b->opcode() == IrOpcode::kAllocate) {
      std::swap(a, b);
    }
    if (a->opcode() == IrOpcode::kAllocate) {
      switch (b->opcode()) {
        case IrOpcode::kAllocate:
        case IrOpcode::kHeapConstant:
        case IrOpcode::kParameter:
          return false;
        default:
          break;
      }
    }
  }
  return true;
}

bool OffsetMayAlias(Node* offset1, MachineRepresentation repr1, Node* offset2,
                    MachineRepresentation repr2) {
  IntPtrMatcher matcher1(offset1);
  IntPtrMatcher matcher2(offset2);
  // If either of the offsets is variable, accesses may alias
  if (!matcher1.HasValue() || !matcher2.HasValue()) {
    return true;
  }
  // Otherwise, we return whether accesses overlap
  intptr_t start1 = matcher1.Value();
  intptr_t end1 = start1 + ElementSizeInBytes(repr1);
  intptr_t start2 = matcher2.Value();
  intptr_t end2 = start2 + ElementSizeInBytes(repr2);
  return !(end1 <= start2 || end2 <= start1);
}

}  // namespace CsaLoadEliminationHelpers

namespace Helpers = CsaLoadEliminationHelpers;

void CsaLoadElimination::AbstractState::Merge(AbstractState const* that,
                                              Zone* zone) {
  FieldInfo empty_info;
  for (std::pair<Field, FieldInfo> entry : field_infos_) {
    if (that->field_infos_.Get(entry.first) != entry.second) {
      field_infos_.Set(entry.first, empty_info);
    }
  }
}

CsaLoadElimination::AbstractState const*
CsaLoadElimination::AbstractState::KillField(Node* kill_object,
                                             Node* kill_offset,
                                             MachineRepresentation kill_repr,
                                             Zone* zone) const {
  FieldInfo empty_info;
  AbstractState* that = new (zone) AbstractState(*this);
  for (std::pair<Field, FieldInfo> entry : that->field_infos_) {
    Field field = entry.first;
    MachineRepresentation field_repr = entry.second.representation;
    if (Helpers::OffsetMayAlias(kill_offset, kill_repr, field.second,
                                field_repr) &&
        Helpers::ObjectMayAlias(kill_object, field.first)) {
      that->field_infos_.Set(field, empty_info);
    }
  }
  return that;
}

CsaLoadElimination::AbstractState const*
CsaLoadElimination::AbstractState::AddField(Node* object, Node* offset,
                                            CsaLoadElimination::FieldInfo info,
                                            Zone* zone) const {
  AbstractState* that = new (zone) AbstractState(*this);
  that->field_infos_.Set({object, offset}, info);
  return that;
}

CsaLoadElimination::FieldInfo CsaLoadElimination::AbstractState::Lookup(
    Node* object, Node* offset) const {
  if (object->IsDead()) {
    return {};
  }
  return field_infos_.Get({object, offset});
}

void CsaLoadElimination::AbstractState::Print() const {
  for (std::pair<Field, FieldInfo> entry : field_infos_) {
    Field field = entry.first;
    Node* object = field.first;
    Node* offset = field.second;
    FieldInfo info = entry.second;
    PrintF("    #%d+#%d:%s -> #%d:%s [repr=%s]\n", object->id(), offset->id(),
           object->op()->mnemonic(), info.value->id(),
           info.value->op()->mnemonic(),
           MachineReprToString(info.representation));
  }
}

Reduction CsaLoadElimination::ReduceLoadFromObject(Node* node,
                                                   ObjectAccess const& access) {
  Node* object = NodeProperties::GetValueInput(node, 0);
  Node* offset = NodeProperties::GetValueInput(node, 1);
  Node* effect = NodeProperties::GetEffectInput(node);
  AbstractState const* state = node_states_.Get(effect);
  if (state == nullptr) return NoChange();

  MachineRepresentation representation = access.machine_type.representation();
  FieldInfo lookup_result = state->Lookup(object, offset);
  if (!lookup_result.IsEmpty()) {
    // Make sure we don't reuse values that were recorded with a different
    // representation or resurrect dead {replacement} nodes.
    Node* replacement = lookup_result.value;
    if (Helpers::IsCompatible(representation, lookup_result.representation) &&
        !replacement->IsDead()) {
      ReplaceWithValue(node, replacement, effect);
      return Replace(replacement);
    }
  }
  FieldInfo info(node, representation);
  state = state->AddField(object, offset, info, zone());

  return UpdateState(node, state);
}

Reduction CsaLoadElimination::ReduceStoreToObject(Node* node,
                                                  ObjectAccess const& access) {
  Node* object = NodeProperties::GetValueInput(node, 0);
  Node* offset = NodeProperties::GetValueInput(node, 1);
  Node* value = NodeProperties::GetValueInput(node, 2);
  Node* effect = NodeProperties::GetEffectInput(node);
  AbstractState const* state = node_states_.Get(effect);
  if (state == nullptr) return NoChange();

  FieldInfo info(value, access.machine_type.representation());
  state = state->KillField(object, offset, info.representation, zone());
  state = state->AddField(object, offset, info, zone());

  return UpdateState(node, state);
}

Reduction CsaLoadElimination::ReduceEffectPhi(Node* node) {
  Node* const effect0 = NodeProperties::GetEffectInput(node, 0);
  Node* const control = NodeProperties::GetControlInput(node);
  AbstractState const* state0 = node_states_.Get(effect0);
  if (state0 == nullptr) return NoChange();
  if (control->opcode() == IrOpcode::kLoop) {
    // Here we rely on having only reducible loops:
    // The loop entry edge always dominates the header, so we can just take
    // the state from the first input, and compute the loop state based on it.
    AbstractState const* state = ComputeLoopState(node, state0);
    return UpdateState(node, state);
  }
  DCHECK_EQ(IrOpcode::kMerge, control->opcode());

  // Shortcut for the case when we do not know anything about some input.
  int const input_count = node->op()->EffectInputCount();
  for (int i = 1; i < input_count; ++i) {
    Node* const effect = NodeProperties::GetEffectInput(node, i);
    if (node_states_.Get(effect) == nullptr) return NoChange();
  }

  // Make a copy of the first input's state and merge with the state
  // from other inputs.
  AbstractState* state = new (zone()) AbstractState(*state0);
  for (int i = 1; i < input_count; ++i) {
    Node* const input = NodeProperties::GetEffectInput(node, i);
    state->Merge(node_states_.Get(input), zone());
  }
  return UpdateState(node, state);
}

Reduction CsaLoadElimination::ReduceStart(Node* node) {
  return UpdateState(node, empty_state());
}

Reduction CsaLoadElimination::ReduceCall(Node* node) {
  Node* value = NodeProperties::GetValueInput(node, 0);
  ExternalReferenceMatcher m(value);
  if (m.Is(ExternalReference::check_object_type())) {
    return PropagateInputState(node);
  }
  return ReduceOtherNode(node);
}

Reduction CsaLoadElimination::ReduceOtherNode(Node* node) {
  if (node->op()->EffectInputCount() == 1) {
    if (node->op()->EffectOutputCount() == 1) {
      Node* const effect = NodeProperties::GetEffectInput(node);
      AbstractState const* state = node_states_.Get(effect);
      // If we do not know anything about the predecessor, do not propagate
      // just yet because we will have to recompute anyway once we compute
      // the predecessor.
      if (state == nullptr) return NoChange();
      // Check if this {node} has some uncontrolled side effects.
      if (!node->op()->HasProperty(Operator::kNoWrite)) {
        state = empty_state();
      }
      return UpdateState(node, state);
    } else {
      return NoChange();
    }
  }
  DCHECK_EQ(0, node->op()->EffectInputCount());
  DCHECK_EQ(0, node->op()->EffectOutputCount());
  return NoChange();
}

namespace {

// After serialization and reloading a snapshot, the roots end up at different
// addresses than where they are right now (during mksnapshot). However, those
// destination addresses are deterministic. Just to test whether this
// optimization is worthwhile, here are the immortal immovable roots from
// version 99a361eec6a0. This list could change by version and also by runtime
// flags such as --jitless which cause pages to be allocated in different
// places.
#ifdef DEBUG
constexpr uintptr_t known_roots[] = {
    0x2a308040121, 0x2a30804021d, 0x2a308040245, 0x2a30804026d, 0x2a30804030d,
    0x2a308040385, 0x2a308040171, 0x2a3080403e5, 0x2a30804044d, 0x2a30804047d,
    0x2a308040149, 0x2a308040489, 0x2a3080404b1, 0x2a3080404d9, 0x2a308040501,
    0x2a308040529, 0x2a308040551, 0x2a3080402cd, 0x2a308040579, 0x2a3080405a1,
    0x2a3080405c9, 0x2a3080405f1, 0x2a308040619, 0x2a308040641, 0x2a30804035d,
    0x2a308040669, 0x2a308040691, 0x2a3080406b9, 0x2a3080406e1, 0x2a3080406e9,
    0x2a3080401b5, 0x2a3080406f1, 0x2a308040751, 0x2a3080407ad, 0x2a308040815,
    0x2a308040875, 0x2a3080408d5, 0x2a3080408fd, 0x2a308040925, 0x2a30804094d,
    0x2a308040975, 0x2a30804099d, 0x2a3080409c5, 0x2a3080409ed, 0x2a308040a15,
    0x2a3080401c5, 0x2a308040a3d, 0x2a308040a65, 0x2a308040a8d, 0x2a308040ab5,
    0x2a308040add, 0x2a308040b05, 0x2a308040b2d, 0x2a308040b55, 0x2a308040b7d,
    0x2a308040ba5, 0x2a308040bcd, 0x2a308040bf5, 0x2a308040c1d, 0x2a308040c45,
    0x2a308040c6d, 0x2a308040c95, 0x2a308040cbd, 0x2a308040ce5, 0x2a308040d0d,
    0x2a308040d35, 0x2a308040d5d, 0x2a308040d85, 0x2a308040dad, 0x2a308040dd5,
    0x2a308040dfd, 0x2a308040e25, 0x2a3080401f5, 0x2a308040e4d, 0x2a308040e75,
    0x2a308040e9d, 0x2a308040ec5, 0x2a308040eed, 0x2a308040f15, 0x2a308040f3d,
    0x2a308040f65, 0x2a308040f8d, 0x2a308040fb5, 0x2a308040fdd, 0x2a308041005,
    0x2a30804102d, 0x2a308041055, 0x2a30804107d, 0x2a3080410a5, 0x2a3080410cd,
    0x2a3080410f5, 0x2a30804111d, 0x2a308040329, 0x2a3080403a1, 0x2a30804018d,
    0x2a308040401, 0x2a308040289, 0x2a30804070d, 0x2a30804076d, 0x2a3080407c9,
    0x2a308040831, 0x2a308040891, 0x2a308041145, 0x2a30804116d, 0x2a3080411a1,
    0x2a3080411a9, 0x2a3080411b1, 0x2a3080411bd, 0x2a3080411f1, 0x2a3080411f9,
    0x2a308041209, 0x2a30804122d, 0x2a308041241, 0x2a308041255, 0x2a308041261,
    0x2a308041275, 0x2a30804129d, 0x2a3080401ed, 0x2a3080412ed, 0x2a308040351,
    0x2a3080403d9, 0x2a3080412f9, 0x2a308041305, 0x2a308041311, 0x2a30804131d,
    0x2a30804135d, 0x2a308041369, 0x2a308041375, 0x2a308041381, 0x2a3080413b9,
    0x2a3080413e1, 0x2a3080413fd, 0x2a30804140d, 0x2a308041425, 0x2a308041439,
    0x2a308041451, 0x2a308041469, 0x2a30804147d, 0x2a308041491, 0x2a3080414a9,
    0x2a3080414bd, 0x2a3080414d5, 0x2a3080414e9, 0x2a308041505, 0x2a308041519,
    0x2a308041535, 0x2a30804154d, 0x2a308041565, 0x2a308041581, 0x2a308041591,
    0x2a3080415a9, 0x2a3080415bd, 0x2a3080415d1, 0x2a3080415e9, 0x2a3080415f9,
    0x2a308041611, 0x2a30804162d, 0x2a30804164d, 0x2a30804166d, 0x2a308041681,
    0x2a308041695, 0x2a3080416a9, 0x2a3080416bd, 0x2a3080416d9, 0x2a3080416fd,
    0x2a30804170d, 0x2a308041725, 0x2a308041739, 0x2a30804174d, 0x2a30804175d,
    0x2a30804176d, 0x2a30804177d, 0x2a30804178d, 0x2a30804179d, 0x2a3080417b1,
    0x2a3080417c9, 0x2a3080417d9, 0x2a3080417f9, 0x2a308041811, 0x2a308041825,
    0x2a308041835, 0x2a308041849, 0x2a30804185d, 0x2a30804186d, 0x2a308041881,
    0x2a308041895, 0x2a3080418a9, 0x2a3080418bd, 0x2a3080418e1, 0x2a308041905,
    0x2a308041929, 0x2a308041949, 0x2a30804196d, 0x2a308041985, 0x2a308041999,
    0x2a3080419ad, 0x2a3080419bd, 0x2a3080419d5, 0x2a3080419e9, 0x2a3080419f9,
    0x2a308041a0d, 0x2a308041a21, 0x2a308041a3d, 0x2a308041a51, 0x2a308041a65,
    0x2a308041a7d, 0x2a308041a91, 0x2a308041aa5, 0x2a308041ab9, 0x2a308041ad1,
    0x2a308041ae9, 0x2a308041afd, 0x2a308041b11, 0x2a308041b2d, 0x2a308041b45,
    0x2a308041b55, 0x2a308041b69, 0x2a308041b81, 0x2a308041b95, 0x2a308041bad,
    0x2a308041bc1, 0x2a308041bd5, 0x2a308041be5, 0x2a308041bfd, 0x2a308041c11,
    0x2a308041c29, 0x2a308041c39, 0x2a308041c4d, 0x2a308041c61, 0x2a308041c75,
    0x2a308041c8d, 0x2a308041c9d, 0x2a308041cad, 0x2a308041cc5, 0x2a308041cd9,
    0x2a308041ce9, 0x2a308041cfd, 0x2a308041d0d, 0x2a308041d29, 0x2a308041d3d,
    0x2a308041d5d, 0x2a308041d75, 0x2a308041d89, 0x2a308041da1, 0x2a308041db9,
    0x2a308041dd9, 0x2a308041ded, 0x2a308041e09, 0x2a308041e21, 0x2a308041e3d,
    0x2a308041e4d, 0x2a308041e61, 0x2a308041e71, 0x2a308041e85, 0x2a308041e99,
    0x2a308041ead, 0x2a308041ec9, 0x2a308041ee5, 0x2a308041ef5, 0x2a308040439,
    0x2a308041f09, 0x2a308041f25, 0x2a308041f39, 0x2a308041f4d, 0x2a308041f65,
    0x2a308041f7d, 0x2a308041f95, 0x2a308041fa9, 0x2a308041fbd, 0x2a308041fd5,
    0x2a308041fed, 0x2a308041ffd, 0x2a308042011, 0x2a308042029, 0x2a308042041,
    0x2a308042059, 0x2a308042071, 0x2a308042089, 0x2a30804209d, 0x2a3080420ad,
    0x2a3080420c9, 0x2a3080420dd, 0x2a3080420f9, 0x2a308042115, 0x2a30804212d,
    0x2a308042145, 0x2a308042155, 0x2a308042169, 0x2a30804217d, 0x2a308042191,
    0x2a3080421a1, 0x2a3080421c1, 0x2a3080421d5, 0x2a3080421ed, 0x2a3080421fd,
    0x2a308042215, 0x2a308042229, 0x2a308042241, 0x2a308042255, 0x2a308042269,
    0x2a30804227d, 0x2a308042299, 0x2a3080422a9, 0x2a3080422c1, 0x2a308040469,
    0x2a3080422d1, 0x2a3080422f1, 0x2a308042305, 0x2a30804231d, 0x2a308042335,
    0x2a308042345, 0x2a308042359, 0x2a308042385, 0x2a308042399, 0x2a3080423b9,
    0x2a3080423d1, 0x2a3080423e1, 0x2a3080423f1, 0x2a308042415, 0x2a308042431,
    0x2a308042445, 0x2a30804245d, 0x2a308042471, 0x2a308042481, 0x2a308042499,
    0x2a3080424b5, 0x2a3080424d1, 0x2a3080424e5, 0x2a3080424f9, 0x2a30804250d,
    0x2a308042521, 0x2a308042535, 0x2a30804254d, 0x2a308042565, 0x2a30804257d,
    0x2a308042595, 0x2a3080425b1, 0x2a3080425cd, 0x2a3080425dd, 0x2a3080425f5,
    0x2a308042609, 0x2a308042619, 0x2a308042629, 0x2a308042641, 0x2a308042651,
    0x2a308042661, 0x2a308042679, 0x2a30804268d, 0x2a3080426a1, 0x2a3080426b1,
    0x2a3080426c9, 0x2a3080426dd, 0x2a3080426f5, 0x2a308042705, 0x2a308042715,
    0x2a308042729, 0x2a30804273d, 0x2a308042755, 0x2a308042765, 0x2a308042775,
    0x2a308042785, 0x2a308042795, 0x2a3080427a5, 0x2a3080427bd, 0x2a3080427cd,
    0x2a3080427e9, 0x2a3080427fd, 0x2a308042811, 0x2a30804282d, 0x2a308042841,
    0x2a308042855, 0x2a308042871, 0x2a308042881, 0x2a308042891, 0x2a3080428a1,
    0x2a3080428b5, 0x2a3080428c9, 0x2a3080428dd, 0x2a3080428f1, 0x2a308042911,
    0x2a308042929, 0x2a30804293d, 0x2a308042955, 0x2a30804296d, 0x2a308042981,
    0x2a308042995, 0x2a3080429a5, 0x2a3080429bd, 0x2a3080429cd, 0x2a3080429e9,
    0x2a308042a01, 0x2a308042a19, 0x2a308042a2d, 0x2a308042a49, 0x2a308042a5d,
    0x2a308042a71, 0x2a308042a85, 0x2a308042a9d, 0x2a308042ab1, 0x2a308042ac5,
    0x2a308042ad9, 0x2a308042ae9, 0x2a308042afd, 0x2a308042b0d, 0x2a308042b1d,
    0x2a308042b35, 0x2a308042b51, 0x2a308042b71, 0x2a308042b85, 0x2a308042b9d,
    0x2a308042bb1, 0x2a308042bcd, 0x2a308042be1, 0x2a308042bf5, 0x2a308042c09,
    0x2a308042c25, 0x2a308042c41, 0x2a308042c55, 0x2a308042c69, 0x2a308042c81,
    0x2a308042c95, 0x2a308042ca5, 0x2a3080413a9, 0x2a308042cc1, 0x2a308042cd5,
    0x2a308042ced, 0x2a308042d01, 0x2a308040429, 0x2a308042d15, 0x2a308042d29,
    0x2a308042d41, 0x2a308042d59, 0x2a308042d71, 0x2a308042d89, 0x2a3080402f5,
    0x2a308042da9, 0x2a308042dc9, 0x2a308042ddd, 0x2a308042df1, 0x2a308042e05,
    0x2a308042e19, 0x2a308042e2d, 0x2a308042e41, 0x2a308042e55, 0x2a308042e65,
    0x2a308042e75, 0x2a308042e89, 0x2a308042e99, 0x2a308042ea9, 0x2a308042eb9,
    0x2a308042ec9, 0x2a308042ed9, 0x2a308042ee9, 0x2a308042ef9, 0x2a308042f09,
    0x2a308042f19, 0x2a308042f29, 0x2a308042f39, 0x2a308042f49, 0x2a308042f59,
    0x2a308042f69, 0x2a308042f79, 0x2a308042f89, 0x2a308042f99, 0x2a308042fa9,
    0x2a308042fb9, 0x2a308042fc9, 0x2a308042fd9, 0x2a308042fe9, 0x2a308042ff9,
    0x2a308043009, 0x2a308043019, 0x2a308043029, 0x2a308043039, 0x2a308043049,
    0x2a308043059, 0x2a308043069, 0x2a308043079, 0x2a308043089, 0x2a308043099,
    0x2a3080430a9, 0x2a3080430b9, 0x2a3080430e9, 0x2a308043115, 0x2a30804313d,
    0x2a308043169, 0x2a308043191, 0x2a3080431bd, 0x2a3080431e9, 0x2a308043215,
    0x2a30804323d, 0x2a30804326d, 0x2a30804329d, 0x2a3080432cd, 0x2a308043305,
    0x2a308043335, 0x2a30804335d, 0x2a308043385, 0x2a3080433ad, 0x2a3080433d5,
    0x2a3080433fd, 0x2a308043425, 0x2a30804344d, 0x2a308043475, 0x2a30804349d,
    0x2a3080434c5, 0x2a3080434ed, 0x2a3080411c9, 0x2a308043515, 0x2a30804353d,
    0x2a308043565, 0x2a30804358d, 0x2a3080435b5, 0x2a3080435dd, 0x2a308043605,
    0x2a308041179, 0x2a30804362d, 0x2a3080412c5, 0x2a308043655, 0x2a30804367d,
    0x2a3080436a5, 0x2a3080436cd, 0x2a3080436f5, 0x2a30804371d, 0x2a308043745,
    0x2a30804376d, 0x2a308043795, 0x2a3080437bd, 0x2a3080437e5, 0x2a30804380d,
    0x2a308043835, 0x2a30804385d, 0x2a308043885, 0x2a3080438ad, 0x2a3080438d5,
    0x2a3080438fd, 0x2a308043925, 0x2a30804394d, 0x2a308043975, 0x2a30804399d,
    0x2a3080439c5, 0x2a3080439ed, 0x2a308043a15, 0x2a308043a3d, 0x2a308043a65,
    0x2a308043a8d, 0x2a308043ab5, 0x2a308043add, 0x2a308043b05, 0x2a308043b2d,
    0x2a308043b55, 0x2a308043b7d, 0x2a308043ba5, 0x2a308043bcd, 0x2a308043bf5,
    0x2a3081c0121, 0x2a3081c0165, 0x2a3081c01a9, 0x2a3081c01ed, 0x2a3081c0231,
    0x2a3081c0275, 0x2a3081c02b9, 0x2a3081c02fd, 0x2a3081c0341, 0x2a3081c0385,
    0x2a3081c03c9, 0x2a3081c040d, 0x2a308200121, 0x2a308200149, 0x2a3081c0459,
    0x2a3081c0499, 0x2a3081c0451, 0x2a3081c04a5, 0x2a3081c04b9, 0x2a3081c04cd,
    0x2a3081c04e1, 0x2a3081c04f5, 0x2a3081c0509, 0x2a3081c051d, 0x2a3081c0531,
    0x2a3081c0545, 0x2a3081c0559, 0x2a3081c056d, 0x2a3081c0581, 0x2a3081c0595,
    0x2a3081c05a9, 0x2a3081c05bd, 0x2a3081c05d1, 0x2a3081c05e5, 0x2a3081c09ed,
    0x2a3081c0df5, 0x2a3081c11fd, 0x2a3081c4615, 0x2a3081c463d, 0x2a3081c4665,
    0x2a3081c468d, 0x2a3081c46b5, 0x2a3081c46dd, 0x2a3081c4705, 0x2a3081c472d,
    0x2a3081c4755, 0x2a3081c477d, 0x2a3081c47a5, 0x2a3081c47cd, 0x2a3081c47f5,
    0x2a3081c481d, 0x2a3081c4845, 0x2a3081c486d, 0x2a3081c4895, 0x2a3081c48bd,
    0x2a3081c48e5, 0x2a3081c490d, 0x2a3081c4935};
#else
constexpr uintptr_t known_roots[] = {
    0x10808040121, 0x1080804021d, 0x10808040245, 0x1080804026d, 0x1080804030d,
    0x10808040385, 0x10808040171, 0x108080403e5, 0x1080804044d, 0x1080804047d,
    0x10808040149, 0x10808040489, 0x108080404b1, 0x108080404d9, 0x10808040501,
    0x10808040529, 0x10808040551, 0x108080402cd, 0x10808040579, 0x108080405a1,
    0x108080405c9, 0x108080405f1, 0x10808040619, 0x10808040641, 0x1080804035d,
    0x10808040669, 0x10808040691, 0x108080406b9, 0x108080406e1, 0x108080406e9,
    0x108080401b5, 0x108080406f1, 0x10808040751, 0x108080407ad, 0x10808040815,
    0x10808040875, 0x108080408d5, 0x108080408fd, 0x10808040925, 0x1080804094d,
    0x10808040975, 0x1080804099d, 0x108080409c5, 0x108080409ed, 0x10808040a15,
    0x108080401c5, 0x10808040a3d, 0x10808040a65, 0x10808040a8d, 0x10808040ab5,
    0x10808040add, 0x10808040b05, 0x10808040b2d, 0x10808040b55, 0x10808040b7d,
    0x10808040ba5, 0x10808040bcd, 0x10808040bf5, 0x10808040c1d, 0x10808040c45,
    0x10808040c6d, 0x10808040c95, 0x10808040cbd, 0x10808040ce5, 0x10808040d0d,
    0x10808040d35, 0x10808040d5d, 0x10808040d85, 0x10808040dad, 0x10808040dd5,
    0x10808040dfd, 0x10808040e25, 0x108080401f5, 0x10808040e4d, 0x10808040e75,
    0x10808040e9d, 0x10808040ec5, 0x10808040eed, 0x10808040f15, 0x10808040f3d,
    0x10808040f65, 0x10808040f8d, 0x10808040fb5, 0x10808040fdd, 0x10808041005,
    0x1080804102d, 0x10808041055, 0x1080804107d, 0x108080410a5, 0x108080410cd,
    0x108080410f5, 0x1080804111d, 0x10808040329, 0x108080403a1, 0x1080804018d,
    0x10808040401, 0x10808040289, 0x1080804070d, 0x1080804076d, 0x108080407c9,
    0x10808040831, 0x10808040891, 0x10808041145, 0x1080804116d, 0x108080411a1,
    0x108080411a9, 0x108080411b1, 0x108080411bd, 0x108080411f1, 0x108080411f9,
    0x10808041209, 0x1080804122d, 0x10808041241, 0x10808041255, 0x10808041261,
    0x10808041275, 0x1080804129d, 0x108080401ed, 0x108080412ed, 0x10808040351,
    0x108080403d9, 0x108080412f9, 0x10808041305, 0x10808041311, 0x1080804131d,
    0x1080804135d, 0x10808041369, 0x10808041375, 0x10808041381, 0x108080413b9,
    0x108080413e1, 0x108080413fd, 0x1080804140d, 0x10808041425, 0x10808041439,
    0x10808041451, 0x10808041469, 0x1080804147d, 0x10808041491, 0x108080414a9,
    0x108080414bd, 0x108080414d5, 0x108080414e9, 0x10808041505, 0x10808041519,
    0x10808041535, 0x1080804154d, 0x10808041565, 0x10808041581, 0x10808041591,
    0x108080415a9, 0x108080415bd, 0x108080415d1, 0x108080415e9, 0x108080415f9,
    0x10808041611, 0x1080804162d, 0x1080804164d, 0x1080804166d, 0x10808041681,
    0x10808041695, 0x108080416a9, 0x108080416bd, 0x108080416d9, 0x108080416fd,
    0x1080804170d, 0x10808041725, 0x10808041739, 0x1080804174d, 0x1080804175d,
    0x1080804176d, 0x1080804177d, 0x1080804178d, 0x1080804179d, 0x108080417b1,
    0x108080417c9, 0x108080417d9, 0x108080417f9, 0x10808041811, 0x10808041825,
    0x10808041835, 0x10808041849, 0x1080804185d, 0x1080804186d, 0x10808041881,
    0x10808041895, 0x108080418a9, 0x108080418bd, 0x108080418e1, 0x10808041905,
    0x10808041929, 0x10808041949, 0x1080804196d, 0x10808041985, 0x10808041999,
    0x108080419ad, 0x108080419bd, 0x108080419d5, 0x108080419e9, 0x108080419f9,
    0x10808041a0d, 0x10808041a21, 0x10808041a3d, 0x10808041a51, 0x10808041a65,
    0x10808041a7d, 0x10808041a91, 0x10808041aa5, 0x10808041ab9, 0x10808041ad1,
    0x10808041ae9, 0x10808041afd, 0x10808041b11, 0x10808041b2d, 0x10808041b45,
    0x10808041b55, 0x10808041b69, 0x10808041b81, 0x10808041b95, 0x10808041bad,
    0x10808041bc1, 0x10808041bd5, 0x10808041be5, 0x10808041bfd, 0x10808041c11,
    0x10808041c29, 0x10808041c39, 0x10808041c4d, 0x10808041c61, 0x10808041c75,
    0x10808041c8d, 0x10808041c9d, 0x10808041cad, 0x10808041cc5, 0x10808041cd9,
    0x10808041ce9, 0x10808041cfd, 0x10808041d0d, 0x10808041d29, 0x10808041d3d,
    0x10808041d5d, 0x10808041d75, 0x10808041d89, 0x10808041da1, 0x10808041db9,
    0x10808041dd9, 0x10808041ded, 0x10808041e09, 0x10808041e21, 0x10808041e3d,
    0x10808041e4d, 0x10808041e61, 0x10808041e71, 0x10808041e85, 0x10808041e99,
    0x10808041ead, 0x10808041ec9, 0x10808041ee5, 0x10808041ef5, 0x10808040439,
    0x10808041f09, 0x10808041f25, 0x10808041f39, 0x10808041f4d, 0x10808041f65,
    0x10808041f7d, 0x10808041f95, 0x10808041fa9, 0x10808041fbd, 0x10808041fd5,
    0x10808041fed, 0x10808041ffd, 0x10808042011, 0x10808042029, 0x10808042041,
    0x10808042059, 0x10808042071, 0x10808042089, 0x1080804209d, 0x108080420ad,
    0x108080420c9, 0x108080420dd, 0x108080420f9, 0x10808042115, 0x1080804212d,
    0x10808042145, 0x10808042155, 0x10808042169, 0x1080804217d, 0x10808042191,
    0x108080421a1, 0x108080421c1, 0x108080421d5, 0x108080421ed, 0x108080421fd,
    0x10808042215, 0x10808042229, 0x10808042241, 0x10808042255, 0x10808042269,
    0x1080804227d, 0x10808042299, 0x108080422a9, 0x108080422c1, 0x10808040469,
    0x108080422d1, 0x108080422f1, 0x10808042305, 0x1080804231d, 0x10808042335,
    0x10808042345, 0x10808042359, 0x10808042385, 0x10808042399, 0x108080423b9,
    0x108080423d1, 0x108080423e1, 0x108080423f1, 0x10808042415, 0x10808042431,
    0x10808042445, 0x1080804245d, 0x10808042471, 0x10808042481, 0x10808042499,
    0x108080424b5, 0x108080424d1, 0x108080424e5, 0x108080424f9, 0x1080804250d,
    0x10808042521, 0x10808042535, 0x1080804254d, 0x10808042565, 0x1080804257d,
    0x10808042595, 0x108080425b1, 0x108080425cd, 0x108080425dd, 0x108080425f5,
    0x10808042609, 0x10808042619, 0x10808042629, 0x10808042641, 0x10808042651,
    0x10808042661, 0x10808042679, 0x1080804268d, 0x108080426a1, 0x108080426b1,
    0x108080426c9, 0x108080426dd, 0x108080426f5, 0x10808042705, 0x10808042715,
    0x10808042729, 0x1080804273d, 0x10808042755, 0x10808042765, 0x10808042775,
    0x10808042785, 0x10808042795, 0x108080427a5, 0x108080427bd, 0x108080427cd,
    0x108080427e9, 0x108080427fd, 0x10808042811, 0x1080804282d, 0x10808042841,
    0x10808042855, 0x10808042871, 0x10808042881, 0x10808042891, 0x108080428a1,
    0x108080428b5, 0x108080428c9, 0x108080428dd, 0x108080428f1, 0x10808042911,
    0x10808042929, 0x1080804293d, 0x10808042955, 0x1080804296d, 0x10808042981,
    0x10808042995, 0x108080429a5, 0x108080429bd, 0x108080429cd, 0x108080429e9,
    0x10808042a01, 0x10808042a19, 0x10808042a2d, 0x10808042a49, 0x10808042a5d,
    0x10808042a71, 0x10808042a85, 0x10808042a9d, 0x10808042ab1, 0x10808042ac5,
    0x10808042ad9, 0x10808042ae9, 0x10808042afd, 0x10808042b0d, 0x10808042b1d,
    0x10808042b35, 0x10808042b51, 0x10808042b71, 0x10808042b85, 0x10808042b9d,
    0x10808042bb1, 0x10808042bcd, 0x10808042be1, 0x10808042bf5, 0x10808042c09,
    0x10808042c25, 0x10808042c41, 0x10808042c55, 0x10808042c69, 0x10808042c81,
    0x10808042c95, 0x10808042ca5, 0x108080413a9, 0x10808042cc1, 0x10808042cd5,
    0x10808042ced, 0x10808042d01, 0x10808040429, 0x10808042d15, 0x10808042d29,
    0x10808042d41, 0x10808042d59, 0x10808042d71, 0x10808042d89, 0x108080402f5,
    0x10808042da9, 0x10808042dc9, 0x10808042ddd, 0x10808042df1, 0x10808042e05,
    0x10808042e19, 0x10808042e2d, 0x10808042e41, 0x10808042e55, 0x10808042e65,
    0x10808042e75, 0x10808042e89, 0x10808042e99, 0x10808042ea9, 0x10808042eb9,
    0x10808042ec9, 0x10808042ed9, 0x10808042ee9, 0x10808042ef9, 0x10808042f09,
    0x10808042f19, 0x10808042f29, 0x10808042f39, 0x10808042f49, 0x10808042f59,
    0x10808042f69, 0x10808042f79, 0x10808042f89, 0x10808042f99, 0x10808042fa9,
    0x10808042fb9, 0x10808042fc9, 0x10808042fd9, 0x10808042fe9, 0x10808042ff9,
    0x10808043009, 0x10808043019, 0x10808043029, 0x10808043039, 0x10808043049,
    0x10808043059, 0x10808043069, 0x10808043079, 0x10808043089, 0x10808043099,
    0x108080430a9, 0x108080430b9, 0x108080430e9, 0x10808043115, 0x1080804313d,
    0x10808043169, 0x10808043191, 0x108080431bd, 0x108080431e9, 0x10808043215,
    0x1080804323d, 0x1080804326d, 0x1080804329d, 0x108080432cd, 0x10808043305,
    0x10808043335, 0x1080804335d, 0x10808043385, 0x108080433ad, 0x108080433d5,
    0x108080433fd, 0x10808043425, 0x1080804344d, 0x10808043475, 0x1080804349d,
    0x108080434c5, 0x108080434ed, 0x108080411c9, 0x10808043515, 0x1080804353d,
    0x10808043565, 0x1080804358d, 0x108080435b5, 0x108080435dd, 0x10808043605,
    0x10808041179, 0x1080804362d, 0x108080412c5, 0x10808043655, 0x1080804367d,
    0x108080436a5, 0x108080436cd, 0x108080436f5, 0x1080804371d, 0x10808043745,
    0x1080804376d, 0x10808043795, 0x108080437bd, 0x108080437e5, 0x1080804380d,
    0x10808043835, 0x1080804385d, 0x10808043885, 0x108080438ad, 0x108080438d5,
    0x108080438fd, 0x10808043925, 0x1080804394d, 0x10808043975, 0x1080804399d,
    0x108080439c5, 0x108080439ed, 0x10808043a15, 0x10808043a3d, 0x10808043a65,
    0x10808043a8d, 0x10808043ab5, 0x10808043add, 0x10808043b05, 0x10808043b2d,
    0x10808043b55, 0x10808043b7d, 0x10808043ba5, 0x10808043bcd, 0x10808043bf5,
    0x10808180121, 0x10808180165, 0x108081801a9, 0x108081801ed, 0x10808180231,
    0x10808180275, 0x108081802b9, 0x108081802fd, 0x10808180341, 0x10808180385,
    0x108081803c9, 0x1080818040d, 0x108081c0121, 0x108081c0149, 0x10808180459,
    0x10808180499, 0x10808180451, 0x108081804a5, 0x108081804b9, 0x108081804cd,
    0x108081804e1, 0x108081804f5, 0x10808180509, 0x1080818051d, 0x10808180531,
    0x10808180545, 0x10808180559, 0x1080818056d, 0x10808180581, 0x10808180595,
    0x108081805a9, 0x108081805bd, 0x108081805d1, 0x108081805e5, 0x108081809ed,
    0x10808180df5, 0x108081811fd, 0x108081815a1, 0x108081815c9, 0x108081815f1,
    0x10808181619, 0x10808181641, 0x10808181669, 0x10808181691, 0x108081816b9,
    0x108081816e1, 0x10808181709, 0x10808181731, 0x10808181759, 0x10808181781,
    0x108081817a9, 0x108081817d1, 0x108081817f9, 0x10808181821, 0x10808181849,
    0x10808181871, 0x10808181899, 0x108081818c1};
#endif

}  // namespace

Reduction CsaLoadElimination::ReduceWord32Equal(Node* node) {
  // A common pattern is to check equality with a known value such as
  // `undefined`. If pointer compression is enabled, then these checks (even in
  // snapshotted code) can be turned into a constant rather than a load from the
  // roots table.
  if (COMPRESS_POINTERS_BOOL) {
    bool changed = false;
    for (int i = 0; i < 2; ++i) {
      Node* input = node->InputAt(i);
      if (input->opcode() == IrOpcode::kHeapConstant) {
        Handle<HeapObject> constant = HeapConstantOf(input->op());
        RootIndex root_index;
        if (isolate()->roots_table().IsRootHandle(constant, &root_index) &&
            RootsTable::IsImmortalImmovable(root_index)) {
          changed = true;
          auto index = static_cast<uint16_t>(root_index);
          CHECK_LT(index * sizeof(known_roots[0]), sizeof(known_roots));
          node->ReplaceInput(i, jsgraph()->Int32Constant(static_cast<int32_t>(
                                    CompressTagged(known_roots[index]))));
        }
      }
    }
    return changed ? Changed(node) : NoChange();
  }
  return NoChange();
}

Reduction CsaLoadElimination::UpdateState(Node* node,
                                          AbstractState const* state) {
  AbstractState const* original = node_states_.Get(node);
  // Only signal that the {node} has Changed, if the information about {state}
  // has changed wrt. the {original}.
  if (state != original) {
    if (original == nullptr || !state->Equals(original)) {
      node_states_.Set(node, state);
      return Changed(node);
    }
  }
  return NoChange();
}

Reduction CsaLoadElimination::PropagateInputState(Node* node) {
  Node* const effect = NodeProperties::GetEffectInput(node);
  AbstractState const* state = node_states_.Get(effect);
  if (state == nullptr) return NoChange();
  return UpdateState(node, state);
}

CsaLoadElimination::AbstractState const* CsaLoadElimination::ComputeLoopState(
    Node* node, AbstractState const* state) const {
  DCHECK_EQ(node->opcode(), IrOpcode::kEffectPhi);
  Node* const control = NodeProperties::GetControlInput(node);
  ZoneQueue<Node*> queue(zone());
  ZoneSet<Node*> visited(zone());
  visited.insert(node);
  for (int i = 1; i < control->InputCount(); ++i) {
    queue.push(node->InputAt(i));
  }
  while (!queue.empty()) {
    Node* const current = queue.front();
    queue.pop();
    if (visited.insert(current).second) {
      if (!current->op()->HasProperty(Operator::kNoWrite)) {
        return empty_state();
      }
      for (int i = 0; i < current->op()->EffectInputCount(); ++i) {
        queue.push(NodeProperties::GetEffectInput(current, i));
      }
    }
  }
  return state;
}

CommonOperatorBuilder* CsaLoadElimination::common() const {
  return jsgraph()->common();
}

Graph* CsaLoadElimination::graph() const { return jsgraph()->graph(); }

Isolate* CsaLoadElimination::isolate() const { return jsgraph()->isolate(); }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
