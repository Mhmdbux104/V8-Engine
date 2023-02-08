// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-interpreter-frame-state.h"

#include "src/maglev/maglev-basic-block.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-graph-builder.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

void KnownNodeAspects::Merge(const KnownNodeAspects& other, Zone* zone) {
  DestructivelyIntersect(node_infos, other.node_infos,
                         [](NodeInfo& lhs, const NodeInfo& rhs) {
                           lhs.MergeWith(rhs);
                           return !lhs.is_empty();
                         });
  DestructivelyIntersect(
      stable_maps, other.stable_maps,
      [zone](ZoneHandleSet<Map>& lhs, const ZoneHandleSet<Map>& rhs) {
        for (Handle<Map> map : rhs) {
          lhs.insert(map, zone);
        }
        // We should always add the value even if the set is empty.
        return true;
      });
  DestructivelyIntersect(
      unstable_maps, other.unstable_maps,
      [zone](ZoneHandleSet<Map>& lhs, const ZoneHandleSet<Map>& rhs) {
        for (Handle<Map> map : rhs) {
          lhs.insert(map, zone);
        }
        // We should always add the value even if the set is empty.
        return true;
      });
  DestructivelyIntersect(loaded_constant_properties,
                         other.loaded_constant_properties);
  DestructivelyIntersect(loaded_properties, other.loaded_properties);
  DestructivelyIntersect(loaded_context_constants,
                         other.loaded_context_constants);
  DestructivelyIntersect(loaded_context_slots, other.loaded_context_slots);
}

// static
MergePointInterpreterFrameState* MergePointInterpreterFrameState::New(
    const MaglevCompilationUnit& info, const InterpreterFrameState& state,
    int merge_offset, int predecessor_count, BasicBlock* predecessor,
    const compiler::BytecodeLivenessState* liveness) {
  MergePointInterpreterFrameState* merge_state =
      info.zone()->New<MergePointInterpreterFrameState>(
          info, predecessor_count, 1,
          info.zone()->NewArray<BasicBlock*>(predecessor_count),
          BasicBlockType::kDefault, liveness);
  if (v8_flags.trace_maglev_graph_building)
    std::cout << "MergePointInterpreterFrameState::New\n";
  int i = 0;
  merge_state->frame_state_.ForEachValue(
      info, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = state.get(reg);
        if (GenericPhi* phi = entry->TryCast<GenericPhi>()) {
          // At this point, {phi} is from the current block (or a predecessor),
          // so we should have already selected a representation for it.
          if (phi->int32_alternative()) {
            DCHECK(phi->int32_alternative()->is_ready());
            entry = phi->int32_alternative();
          } else {
            DCHECK(phi->tagged_alternative()->is_ready());
            entry = phi->tagged_alternative();
          }
        }
        if (v8_flags.trace_maglev_graph_building) {
          std::cout << "  Created " << reg.ToString() << ": "
                    << PrintNodeLabel(info.graph_labeller(), entry) << "\n";
        }
        // Initialise the alternatives list and cache the alternative
        // representations of the node.
        Alternatives::List* per_predecessor_alternatives =
            new (&merge_state->per_predecessor_alternatives_[i])
                Alternatives::List();
        per_predecessor_alternatives->Add(info.zone()->New<Alternatives>(
            state.known_node_aspects().TryGetInfoFor(entry)));

        i++;
      });
  merge_state->predecessors_[0] = predecessor;
  merge_state->known_node_aspects_ =
      state.known_node_aspects().Clone(info.zone());
  return merge_state;
}

// static
MergePointInterpreterFrameState* MergePointInterpreterFrameState::NewForLoop(
    const InterpreterFrameState& start_state, const MaglevCompilationUnit& info,
    int merge_offset, int predecessor_count,
    const compiler::BytecodeLivenessState* liveness,
    const compiler::LoopInfo* loop_info) {
  MergePointInterpreterFrameState* state =
      info.zone()->New<MergePointInterpreterFrameState>(
          info, predecessor_count, 0,
          info.zone()->NewArray<BasicBlock*>(predecessor_count),
          BasicBlockType::kLoopHeader, liveness);
  if (loop_info->resumable()) {
    state->known_node_aspects_ =
        info.zone()->New<KnownNodeAspects>(info.zone());
    state->is_resumable_loop_ = true;
  }
  auto& assignments = loop_info->assignments();
  auto& frame_state = state->frame_state_;
  int i = 0;
  frame_state.ForEachParameter(
      info, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = nullptr;
        if (assignments.ContainsParameter(reg.ToParameterIndex())) {
          entry = state->NewLoopPhi(info.zone(), reg, merge_offset);
        } else if (state->is_resumable_loop()) {
          // Copy initial values out of the start state.
          entry = start_state.get(reg);
          // TODO: this could fail, handle GenericPhis.
          DCHECK(!entry->Is<GenericPhi>());
          // Initialise the alternatives list for this value.
          new (&state->per_predecessor_alternatives_[i]) Alternatives::List();
          DCHECK(entry->Is<InitialValue>());
        }
        ++i;
      });
  // TODO(v8:7700): Add contexts into assignment analysis.
  frame_state.context(info) = state->NewLoopPhi(
      info.zone(), interpreter::Register::current_context(), merge_offset);
  frame_state.ForEachLocal(
      info, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = nullptr;
        if (assignments.ContainsLocal(reg.index())) {
          entry = state->NewLoopPhi(info.zone(), reg, merge_offset);
        }
      });
  DCHECK(!frame_state.liveness()->AccumulatorIsLive());
  return state;
}

// static
MergePointInterpreterFrameState*
MergePointInterpreterFrameState::NewForCatchBlock(
    const MaglevCompilationUnit& unit,
    const compiler::BytecodeLivenessState* liveness, int handler_offset,
    interpreter::Register context_register, Graph* graph, bool is_inline) {
  Zone* const zone = unit.zone();
  MergePointInterpreterFrameState* state =
      zone->New<MergePointInterpreterFrameState>(
          unit, 0, 0, nullptr, BasicBlockType::kExceptionHandlerStart,
          liveness);
  auto& frame_state = state->frame_state_;
  // If the accumulator is live, the ExceptionPhi associated to it is the
  // first one in the block. That ensures it gets kReturnValue0 in the
  // register allocator. See
  // StraightForwardRegisterAllocator::AllocateRegisters.
  if (frame_state.liveness()->AccumulatorIsLive()) {
    frame_state.accumulator(unit) = state->NewExceptionPhi(
        zone, interpreter::Register::virtual_accumulator(), handler_offset);
  }
  frame_state.ForEachParameter(
      unit, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = state->NewExceptionPhi(zone, reg, handler_offset);
      });
  frame_state.context(unit) =
      state->NewExceptionPhi(zone, context_register, handler_offset);
  frame_state.ForEachLocal(
      unit, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = state->NewExceptionPhi(zone, reg, handler_offset);
      });
  state->known_node_aspects_ = zone->New<KnownNodeAspects>(zone);
  return state;
}

MergePointInterpreterFrameState::MergePointInterpreterFrameState(
    const MaglevCompilationUnit& info, int predecessor_count,
    int predecessors_so_far, BasicBlock** predecessors, BasicBlockType type,
    const compiler::BytecodeLivenessState* liveness)
    : predecessor_count_(predecessor_count),
      predecessors_so_far_(predecessors_so_far),
      predecessors_(predecessors),
      basic_block_type_(type),
      generic_phis_(info.zone()),
      frame_state_(info, liveness),
      per_predecessor_alternatives_(
          info.zone()->NewArray<Alternatives::List>(frame_state_.size(info))) {}

void MergePointInterpreterFrameState::Merge(
    MaglevCompilationUnit& compilation_unit,
    ZoneMap<int, SmiConstant*>& smi_constants, InterpreterFrameState& unmerged,
    BasicBlock* predecessor, int merge_offset,
    MaglevGraphBuilder* graph_builder) {
  if (v8_flags.trace_maglev_graph_building) std::cout << "Merge - merge_offset = " << merge_offset << "\n";
  if (v8_flags.trace_maglev_graph_building) std::cout << "Block type: " << static_cast<int>(basic_block_type_) << "\n";
  DCHECK_GT(predecessor_count_, 1);
  DCHECK_LT(predecessors_so_far_, predecessor_count_);
  predecessors_[predecessors_so_far_] = predecessor;

  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "Merging..." << std::endl;
  }
  int i = 0;
  frame_state_.ForEachValue(compilation_unit, [&](ValueNode*& value,
                                                  interpreter::Register reg) {
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << "  " << reg.ToString() << ": "
                << PrintNodeLabel(compilation_unit.graph_labeller(), value)
                << " <- "
                << PrintNodeLabel(compilation_unit.graph_labeller(),
                                  unmerged.get(reg));
    }
    value = MergeValue(compilation_unit, smi_constants, reg,
                       unmerged.known_node_aspects(), value, unmerged.get(reg),
                       per_predecessor_alternatives_[i], merge_offset,
                       graph_builder);
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << " => "
                << PrintNodeLabel(compilation_unit.graph_labeller(), value)
                << ": " << PrintNode(compilation_unit.graph_labeller(), value)
                << std::endl;
    }
    ++i;
  });

  if (known_node_aspects_ == nullptr) {
    DCHECK(is_unmerged_loop());
    DCHECK_EQ(predecessors_so_far_, 0);
    known_node_aspects_ = unmerged.known_node_aspects().CloneForLoopHeader(
        compilation_unit.zone());
  } else {
    known_node_aspects_->Merge(unmerged.known_node_aspects(),
                               compilation_unit.zone());
  }

  predecessors_so_far_++;
  DCHECK_LE(predecessors_so_far_, predecessor_count_);
}

void MergePointInterpreterFrameState::MergeLoop(
    MaglevCompilationUnit& compilation_unit,
    ZoneMap<int, SmiConstant*>& smi_constants,
    InterpreterFrameState& loop_end_state, BasicBlock* loop_end_block,
    int merge_offset, MaglevGraphBuilder* graph_builder) {
  if (v8_flags.trace_maglev_graph_building) std::cout << "MergeLoop - merge_offset = " << merge_offset << "\n";
  // This should be the last predecessor we try to merge.
  DCHECK_EQ(predecessors_so_far_, predecessor_count_ - 1);
  DCHECK(is_unmerged_loop());
  predecessors_[predecessor_count_ - 1] = loop_end_block;

  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "Merging loop backedge..." << std::endl;
  }
  frame_state_.ForEachValue(compilation_unit, [&](ValueNode* value,
                                                  interpreter::Register reg) {
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << "  " << reg.ToString() << ": "
                << PrintNodeLabel(compilation_unit.graph_labeller(), value)
                << " <- "
                << PrintNodeLabel(compilation_unit.graph_labeller(),
                                  loop_end_state.get(reg));
    }
    MergeLoopValue(compilation_unit, smi_constants, reg,
                   loop_end_state.known_node_aspects(), value,
                   loop_end_state.get(reg), merge_offset, graph_builder);
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << " => "
                << PrintNodeLabel(compilation_unit.graph_labeller(), value)
                << ": " << PrintNode(compilation_unit.graph_labeller(), value)
                << std::endl;
    }
  });
  predecessors_so_far_++;
  DCHECK_EQ(predecessors_so_far_, predecessor_count_);
}

namespace {

// TODO(victorgomes): Consider refactor this function to share code with
// MaglevGraphBuilder::GetSmiConstant.
// SmiConstant* GetSmiConstant(MaglevCompilationUnit& compilation_unit,
//                             ZoneMap<int, SmiConstant*>& smi_constants,
//                             int constant) {
//   DCHECK(Smi::IsValid(constant));
//   auto it = smi_constants.find(constant);
//   if (it == smi_constants.end()) {
//     SmiConstant* node = Node::New<SmiConstant>(compilation_unit.zone(), 0,
//                                                Smi::FromInt(constant));
//     compilation_unit.RegisterNodeInGraphLabeller(node);
//     smi_constants.emplace(constant, node);
//     return node;
//   }
//   return it->second;
// }

// ValueNode* EnsureTagged(MaglevCompilationUnit& compilation_unit,
//                         ZoneMap<int, SmiConstant*>& smi_constants,
//                         const KnownNodeAspects& known_node_aspects,
//                         ValueNode* value, BasicBlock* predecessor) {
//   if (value->properties().value_representation() ==
//       ValueRepresentation::kTagged) {
//     return value;
//   }

//   auto info_it = known_node_aspects.FindInfo(value);
//   const NodeInfo* info =
//       known_node_aspects.IsValid(info_it) ? &info_it->second : nullptr;
//   if (info && info->tagged_alternative) {
//     return info->tagged_alternative;
//   }
//   return NonTaggedToTagged(compilation_unit, smi_constants,
//                            info ? info->type : NodeType::kUnknown, value,
//                            predecessor);
// }

}  // namespace

void MergePointInterpreterFrameState::InitializeGenericPhi(
    MaglevCompilationUnit& compilation_unit, ValueNode* initial_value,
    GenericPhi* phi, int predecessors_so_far, MaglevGraphBuilder* graph_builder,
    Alternatives::List* per_predecessor_alternatives) {

  // TODO: share the "get initial_int32 & initial_tagged" code with AddNodeToPhi.
  ValueNode* initial_int32 = nullptr;
  if (initial_value->properties().value_representation() ==
      ValueRepresentation::kInt32) {
    initial_int32 = initial_value;
  } else if (initial_value->Is<GenericPhi>()) {
    initial_int32 = initial_value->Cast<GenericPhi>()->int32_alternative();
  } else if (SmiConstant* constant = initial_value->TryCast<SmiConstant>()) {
    // We can trivially at compile time convert a Smi into a Int32. So we do
    // that: {unmerged} can then be used both as tagged and untagged.
    initial_int32 = graph_builder->GetInt32Constant(constant->value().value());
  }

  ValueNode* initial_tagged = nullptr;
  if (initial_value->Is<GenericPhi>()) {
    // GenericPhi has a kTagged ValueRepresentation, so it's important to check
    // Is<GeneriPhi> before checking the value_representation: in the case of a
    // GenericPhi, we always want the tagged alternative.
    initial_tagged = initial_value->Cast<GenericPhi>()->tagged_alternative();
  } else if (initial_value->properties().value_representation() ==
             ValueRepresentation::kTagged) {
    initial_tagged = initial_value;
  }

  // Checking which alternatives are going to be needed.
  bool needs_int32_alternative = initial_int32 != nullptr;
  bool needs_tagged_alternative = initial_tagged != nullptr;
  for (const Alternatives* alt : *per_predecessor_alternatives) {
    needs_int32_alternative |= alt->int32_alternative() != nullptr;
    needs_tagged_alternative |= alt->tagged_alternative() != nullptr;
  }

  // TODO: if both {needs_int32_alternative} and {needs_tagged_alternative} are
  // false, it could be because the node is a Float I think. In that case we
  // should either have a Float representation, or tag the Float representation.

#define SET_ALTERNATIVE(Kind, kind)                                       \
  if (needs_##kind##_alternative) {                                       \
    Kind##Phi* kind##_phi =                                               \
        Node::New<Kind##Phi>(compilation_unit.zone(), predecessor_count_, \
                             phi->owner(), phi->merge_offset(), phi);     \
    if (initial_##kind != nullptr) {                                      \
      for (int i = 0; i < predecessors_so_far; i++) {                     \
        kind##_phi->set_input(i, initial_##kind);                         \
      }                                                                   \
    } else {                                                              \
      int i = 0;                                                          \
      for (const Alternatives* alt : *per_predecessor_alternatives) {     \
        kind##_phi->set_input(i++, alt->int32_alternative());             \
      }                                                                   \
    }                                                                     \
    phi->set_##kind##_alternative(kind##_phi);                            \
  }

  SET_ALTERNATIVE(Int32, int32)
  SET_ALTERNATIVE(Tagged, tagged)
}

void MergePointInterpreterFrameState::AddNodeToPhi(
    MaglevCompilationUnit& compilation_unit, ValueNode* unmerged,
    GenericPhi* phi, const NodeInfo* info, int predecessors_so_far,
    MaglevGraphBuilder* graph_builder) {
  if (v8_flags.trace_maglev_graph_building) std::cout << "AddNodeToPhi. phi=" << phi << " node=" << unmerged << "\n";
  if (v8_flags.trace_maglev_graph_building) std::cout << "phi = " << PrintNode(graph_builder->graph_labeller(), phi)
            << "\n";
  if (v8_flags.trace_maglev_graph_building) std::cout << "node = " << PrintNode(graph_builder->graph_labeller(), unmerged)
            << "\n";

  // Loop Phis are created without calling InitializeGenericPhi, so we need to
  // initialize now. We can't call InitializeGenericPhi because we don't have
  // the per_predecessor_alternatives :'(
  bool is_first_input = predecessors_so_far == 0;

  TaggedPhi* tagged_phi = phi->tagged_alternative();
  Int32Phi* int32_phi = phi->int32_alternative();
  Uint32Phi* uint32_phi = phi->uint32_alternative();
  Float64Phi* float64_phi = phi->float64_alternative();

#define GET_INITIAL_VALUE_FOR_ALT(Type, type)                      \
  ValueNode* type##_unmerged = nullptr;                            \
  if (GenericPhi* generic_phi = unmerged->TryCast<GenericPhi>()) { \
    type##_unmerged = generic_phi->type##_alternative();           \
  } else if (unmerged->properties().value_representation() ==      \
             ValueRepresentation::k##Type) {                       \
    type##_unmerged = unmerged;                                    \
  } else if (info && info->type##_alternative) {                   \
    type##_unmerged = info->type##_alternative;                    \
  }

GET_INITIAL_VALUE_FOR_ALT(Tagged, tagged)
GET_INITIAL_VALUE_FOR_ALT(Int32, int32)
GET_INITIAL_VALUE_FOR_ALT(Float64, float64)
// TODO: uncomment after rebasing, once NodeInfo have uint32 alternatives.
// GET_INITIAL_VALUE_FOR_ALT(Uint32, uint32)
ValueNode* uint32_unmerged = nullptr;

if (SmiConstant* constant = unmerged->TryCast<SmiConstant>()) {
  // We can easily convert a SmiConstant into a Int32, Uint32 or Float64.
  if (!int32_unmerged) {
    int32_unmerged =
          graph_builder->GetInt32Constant(constant->value().value());
  }
  if (!float64_unmerged) {
    int32_unmerged =
          graph_builder->GetFloat64Constant(constant->value().value());
  }
  if (!uint32_unmerged) {
    // TODO: is this correct?
    uint32_unmerged = graph_builder->GetInt32Constant(constant->value().value());
  }
}

  // ValueNode* tagged_unmerged = nullptr;
  // if (unmerged->Is<GenericPhi>()) {
  //   // GenericPhi has a kTagged ValueRepresentation, so it's important to check
  //   // Is<GeneriPhi> before checking the value_representation: in the case of a
  //   // GenericPhi, we always want the tagged alternative.
  //   if (v8_flags.trace_maglev_graph_building)
  //     std::cout << "Trying to get GenericPhi tagged alt...\n";
  //   // If this GenericPhi has a Tagged alternative, then it has to be ready.
  //   DCHECK_IMPLIES(
  //       unmerged->Cast<GenericPhi>()->tagged_alternative() != nullptr,
  //       unmerged->Cast<GenericPhi>()->tagged_alternative()->is_ready());
  //   tagged_unmerged = unmerged->Cast<GenericPhi>()->tagged_alternative();
  // } else if (unmerged->properties().value_representation() ==
  //            ValueRepresentation::kTagged) {
  //   tagged_unmerged = unmerged;
  // } else if (info && info->tagged_alternative) {
  //   tagged_unmerged = info->tagged_alternative;
  // }

// ValueNode* int32_unmerged = nullptr;
// if (int32_phi != nullptr || is_first_input) {
//   if (unmerged->properties().value_representation() ==
//       ValueRepresentation::kInt32) {
//     int32_unmerged = unmerged;
//   } else if (unmerged->Is<GenericPhi>()) {
//     if (v8_flags.trace_maglev_graph_building)
//       std::cout << "Trying to get GenericPhi int32 alt...\n";
//     int32_unmerged = unmerged->Cast<GenericPhi>()->int32_alternative();
//   } else if (info && info->int32_alternative) {
//     int32_unmerged = info->int32_alternative;
//   } else if (SmiConstant* constant = unmerged->TryCast<SmiConstant>()) {
//     // We can trivially at compile time convert a Smi into a Int32. So we do
//     // that: {unmerged} can then be used both as tagged and untagged.
//     int32_unmerged =
//         graph_builder->GetInt32Constant(constant->value().value());
//   }
// } else {
//   // If {int32_phi} is nullptr, then one of the previous inputs of this Phi
//   // doesn't have an Int32 alternative. Since we don't want to have to insert
//   // potentially-deopting untagging operations on nodes that initially
//   // couldn't deopt (to avoid deopt loops), this Phi will simply not have an
//   // Int32 alternative.
// }

if (is_first_input) {
#define ALLOC_ALT_PHI(Type, type)                                       \
if (type##_unmerged) {                                                  \
  DCHECK_NULL(type##_phi);                                              \
  type##_phi =                                                          \
      Node::New<Type##Phi>(compilation_unit.zone(), predecessor_count_, \
                           phi->owner(), phi->merge_offset(), phi);     \
}

  ALLOC_ALT_PHI(Tagged, tagged)
  ALLOC_ALT_PHI(Int32, int32)
  ALLOC_ALT_PHI(Float64, float64)
  ALLOC_ALT_PHI(Uint32, uint32)
#undef ALLOC_ALT_PHI
} else {
  // If this is not the 1st input, then we keep only the alternatives for
  // which the Phi has corresponding alternatives.
  if (int32_unmerged && !int32_phi) {
    int32_unmerged = nullptr;
  }
  if (float64_unmerged && !float64_phi) {
    float64_unmerged = nullptr;
  }
  if (uint32_unmerged && !uint32_phi) {
    uint32_unmerged = nullptr;
  }
}

if (int32_phi && int32_phi->is_ready() && !int32_unmerged) {
  // We are setting the backedge of a loop phi, so we need to accomodate the
  // representation that is already here.
  DCHECK(phi->state()->is_loop() &&
         predecessors_so_far == predecessor_count_ - 1);
  if (uint32_unmerged) {
    int32_unmerged = graph_builder->AddNewNodeInBlock<CheckedUint32ToInt32>(
        graph_builder->current_block(), {uint32_unmerged});
  } else if (float64_unmerged) {
    int32_unmerged = graph_builder->AddNewNodeInBlock<CheckedTruncateFloat64ToInt32>(
        graph_builder->current_block(), {float64_unmerged});
  } else {
    DCHECK_NOT_NULL(tagged_unmerged);
    int32_unmerged = graph_builder->FromTaggedToInt32(
        tagged_unmerged, graph_builder->current_block());
  }
}

if (uint32_phi && uint32_phi->is_ready() && !uint32_unmerged) {
  // We are setting the backedge of a loop phi, so we need to accomodate the
  // representation that is already here.
  DCHECK(phi->state()->is_loop() &&
         predecessors_so_far == predecessor_count_ - 1);
  if (int32_unmerged) {
    uint32_unmerged = graph_builder->AddNewNodeInBlock<CheckedInt32ToUint32>(
        graph_builder->current_block(), {int32_unmerged});
  } else if (float64_unmerged) {
    uint32_unmerged = graph_builder->AddNewNodeInBlock<CheckedTruncateFloat64ToUint32>(
        graph_builder->current_block(), {float64_unmerged});
  } else {
    DCHECK_NOT_NULL(tagged_unmerged);
    uint32_unmerged = graph_builder->AddNewNodeInBlock<CheckedInt32ToUint32>(
        graph_builder->current_block(),
        {graph_builder->FromTaggedToInt32(tagged_unmerged,
                                          graph_builder->current_block())});
  }
}

if (float64_phi && float64_phi->is_ready() && !float64_unmerged) {
  // We are setting the backedge of a loop phi, so we need to accomodate the
  // representation that is already here.
  DCHECK(phi->state()->is_loop() &&
         predecessors_so_far == predecessor_count_ - 1);
  if (int32_unmerged) {
    float64_unmerged = graph_builder->AddNewNodeInBlock<ChangeInt32ToFloat64>(
        graph_builder->current_block(), {int32_unmerged});
  } else if (uint32_unmerged) {
    float64_unmerged = graph_builder->AddNewNodeInBlock<ChangeUint32ToFloat64>(
        graph_builder->current_block(), {uint32_unmerged});
  } else {
    DCHECK_NOT_NULL(tagged_unmerged);
    float64_unmerged = graph_builder->AddNewNodeInBlock<CheckedFloat64Unbox>(
        graph_builder->current_block(), {tagged_unmerged});
  }
}

if (tagged_phi && tagged_phi->is_ready() && !tagged_unmerged) {
  // We are setting the backedge of a loop phi, so we need to accomodate the
  // representation that is already here.
  DCHECK(phi->state()->is_loop() &&
         predecessors_so_far == predecessor_count_ - 1);
  if (int32_unmerged) {
    tagged_unmerged = graph_builder->AddNewNodeInBlock<Int32ToNumber>(
        graph_builder->current_block(), {int32_unmerged});
  } else if (uint32_unmerged) {
    tagged_unmerged = graph_builder->AddNewNodeInBlock<Uint32ToNumber>(
        graph_builder->current_block(), {uint32_unmerged});
  } else {
    DCHECK_NOT_NULL(float64_unmerged);
    tagged_unmerged = graph_builder->AddNewNodeInBlock<Float64Box>(
        graph_builder->current_block(), {float64_unmerged});
  }
}

// TODO: this is a bit weird: at least one should be true? no?
if (!int32_unmerged && !float64_unmerged
    /*&& !uint32_unmerged*/ &&!tagged_unmerged) {
  // No alternative is available. We'll insert a tagging operation for whatever
  // {unmerged} is.
  tagged_unmerged = graph_builder->NonTaggedToTagged(
      NodeType::kUnknown, unmerged, graph_builder->current_block());
}

if (int32_phi && !int32_unmerged) {
  // We used to have a int32 phi alternative, but the current node doesn't have
  // one, so we'll get rid of this alternative.
  XXX
}

if (!int32_unmerged) {
  DCHECK(tagged_unmerged);
  if (int32_phi && int32_phi->is_ready()) {
    // If {int32_phi} is already ready, then it's a loop Phi, which we already
    // decided to keep as Int32, and we are currently merging its backedge. In
    // that case, we insert an untagging operation.
    DCHECK(phi->state()->is_loop() &&
           predecessors_so_far == predecessor_count_ - 1);
    // {tagged_unmerged} shouldn't be null; otherwise we have nothing to
    // untag.
    DCHECK_NOT_NULL(tagged_unmerged);
    // FromTaggedToInt32 requires current_interpreter_frame_ to be correct. As
    // far as I can tell, this is always the case, but we should find a way to
    // make sure that this is the case.
    int32_unmerged = graph_builder->FromTaggedToInt32(
        tagged_unmerged, graph_builder->current_block());
  } else {
    // If {unmerged} doesn't have an Int32 alternative, this Phi can't have an
    // Int32 alternative either, see comment above.
    if (int32_phi) {
      // If {int32_phi} is not nullptr, it means that the previous inputs of
      // this Phi had a Int32 alternative, which means that it's possible that
      // they didn't have a Tagged alternative. When that's the case, we need
      // to insert a Tagging node.
      if (tagged_phi == nullptr) {
        // If none of the other inputs of the Phi had a tagged alternative
        // ready, then {tagged_phi} is nullptr at this point.
        Node::New<TaggedPhi>(compilation_unit.zone(), predecessor_count_,
                             phi->owner(), phi->merge_offset(), phi);
        // TODO: do I really need to set inputs to nullptr??
        for (int i = 0; i < predecessors_so_far; i++) {
          tagged_phi->set_input(i, nullptr);
        }
      }
      for (int i = 0; i < predecessors_so_far; i++) {
        if (tagged_phi->input(i).node() == nullptr) {
          // We need to get the tagged input from the untagged one.
          DCHECK_NOT_NULL(int32_phi->input(i).node());
          tagged_phi->set_input(
              i, graph_builder->FromInt32ToTagged(NodeType::kUnknown,
                                                  int32_phi->input(i).node(),
                                                  predecessor_at(i)));
        }
      }
    }
    int32_phi = nullptr;
  }
}

if (v8_flags.trace_maglev_graph_building)
  std::cout << "Int32alt: " << int32_unmerged
            << " -- taggedalt: " << tagged_unmerged << "\n";

// TODO: if both {int32_unmerged} and {tagged_unmerged} are nullptr, it could
// be because the node is a Float I think. In that case we should either have
// a Float representation, or tag the Float representation.

DCHECK(int32_unmerged || tagged_unmerged);

if (int32_phi || (int32_unmerged && is_first_input)) {
  DCHECK_NOT_NULL(int32_unmerged);
  if (v8_flags.trace_maglev_graph_building)
    std::cout << "Will have a int32 alternative\n";
  if (is_first_input) {
    // For the 1st input of a LoopPhi, the tagged and untagged Phis aren't
    // created yet.
    int32_phi = Node::New<Int32Phi>(compilation_unit.zone(), predecessor_count_,
                                    phi->owner(), phi->merge_offset(), phi);
  }
  int32_phi->set_input(predecessors_so_far, int32_unmerged);
}

if (tagged_phi || tagged_unmerged) {
  if (v8_flags.trace_maglev_graph_building)
    std::cout << "Will have a tagged alternative\n";
  if (tagged_phi == nullptr) {
    // None of the nodes seen so far for this Phi had an int32 alternative.
    tagged_phi =
        Node::New<TaggedPhi>(compilation_unit.zone(), predecessor_count_,
                             phi->owner(), phi->merge_offset(), phi);
    for (int i = 0; i < predecessors_so_far; i++) {
      // If this input had a tagged alternative, the TaggedPhi would already
      // have been created earlier, and this input would already be set.
      tagged_phi->set_input(i, nullptr);
    }
  }
  if (tagged_phi->is_ready() && tagged_unmerged == nullptr) {
    // If {tagged_phi} is already ready, then it's a loop Phi, which we
    // already decided should be tagged, and we are currently merging its
    // backedge. In that case, we insert an tagging operation if {unmerged}
    // doesn't already have a tagged representation.
    DCHECK(phi->state()->is_loop() &&
           predecessors_so_far == predecessor_count_ - 1);
    // {int32_unmerged} shouldn't be null; otherwise we have nothing to
    // untag.
    DCHECK_NOT_NULL(int32_unmerged);
    tagged_unmerged = graph_builder->NonTaggedToTagged(
        NodeType::kUnknown, int32_unmerged, graph_builder->current_block());
  }
  tagged_phi->set_input(predecessors_so_far, tagged_unmerged);
}

DCHECK(tagged_phi != nullptr || int32_phi != nullptr);

phi->set_tagged_alternative(tagged_phi);
phi->set_int32_alternative(int32_phi);
}

ValueNode* MergePointInterpreterFrameState::MergeValue(
    MaglevCompilationUnit& compilation_unit,
    ZoneMap<int, SmiConstant*>& smi_constants, interpreter::Register owner,
    const KnownNodeAspects& unmerged_aspects, ValueNode* merged,
    ValueNode* unmerged, Alternatives::List& per_predecessor_alternatives,
    int merge_offset, MaglevGraphBuilder* graph_builder) {
  if (v8_flags.trace_maglev_graph_building) std::cout << "Merge value " << unmerged << " to " << merged << "\n";
  // If the merged node is null, this is a pre-created loop header merge
  // frame will null values for anything that isn't a loop Phi.

  if (GenericPhi* phi = unmerged->TryCast<GenericPhi>()) {
    // if {unmerged} is a GenericPhi, it should already have a selected
    // representation, so we can just extract it now.
    if (phi->has_int32_alternative()) {
      DCHECK(phi->int32_alternative()->is_ready());
      unmerged = phi->int32_alternative();
    } else {
      DCHECK(phi->tagged_alternative()->is_ready());
      unmerged = phi->tagged_alternative();
    }
  }

  if (merged == nullptr) {
    if (v8_flags.trace_maglev_graph_building) std::cout << "merged == nullptr\n";
    DCHECK(is_unmerged_loop());
    DCHECK_EQ(predecessors_so_far_, 0);
    // Initialise the alternatives list and cache the alternative
    // representations of the node.
    new (&per_predecessor_alternatives) Alternatives::List();
    per_predecessor_alternatives.Add(compilation_unit.zone()->New<Alternatives>(
        unmerged_aspects.TryGetInfoFor(unmerged)));
    return unmerged;
  }

  GenericPhi* result = merged->TryCast<GenericPhi>();
  if (result != nullptr && result->merge_offset() == merge_offset) {
    if (v8_flags.trace_maglev_graph_building) std::cout << "The Phi is already here\n";
    // It's possible that merged == unmerged at this point since loop-phis are
    // not dropped if they are only assigned to themselves in the loop.
    DCHECK_EQ(result->owner(), owner);
    AddNodeToPhi(compilation_unit, unmerged, result,
                 unmerged_aspects.TryGetInfoFor(unmerged), predecessors_so_far_,
                 graph_builder);
    return result;
  }

  if (merged == unmerged) {
    if (v8_flags.trace_maglev_graph_building) std::cout << "merged == unmerged\n";
    // Cache the alternative representations of the unmerged node.
    DCHECK_EQ(per_predecessor_alternatives.LengthForTest(),
              predecessors_so_far_);
    per_predecessor_alternatives.Add(compilation_unit.zone()->New<Alternatives>(
        unmerged_aspects.TryGetInfoFor(unmerged)));
    return merged;
  }

  // Up to this point all predecessors had the same value for this interpreter
  // frame slot. Now that we find a distinct value, insert a copy of the first
  // value for each predecessor seen so far, in addition to the new value.
  // TODO(verwaest): Unclear whether we want this for Maglev: Instead of
  // letting the register allocator remove phis, we could always merge through
  // the frame slot. In that case we only need the inputs for representation
  // selection, and hence could remove duplicate inputs. We'd likely need to
  // attach the interpreter register to the phi in that case?
  if (v8_flags.trace_maglev_graph_building) std::cout << "Gonna create a Phi and do the usual\n";
  result = Node::New<GenericPhi>(compilation_unit.zone(), /*input_count*/0, owner,
                                 merge_offset, this);
  if (v8_flags.trace_maglev_graph_building) std::cout << "Regular Phi: " << result << "\n";
  InitializeGenericPhi(compilation_unit, merged, result, predecessors_so_far_,
                       graph_builder, &per_predecessor_alternatives);

  // if (v8_flags.trace_maglev_graph_building) {
  //   for (int i = 0; i < predecessor_count_; i++) {
  //     result->set_input(i, nullptr);
  //   }
  // }


  const NodeInfo* info = unmerged_aspects.TryGetInfoFor(unmerged);
  AddNodeToPhi(compilation_unit, unmerged, result, info, predecessors_so_far_,
               graph_builder);

  // This is commented because AddNodeToPhi now takes care of this.
  // Int32Phi* int32_phi = nullptr;
  // TaggedPhi* tagged_phi = nullptr;
  // if (merged->properties().value_representation() ==
  //         ValueRepresentation::kTagged) {
  //   tagged_phi = Node::New<TaggedPhi>(compilation_unit.zone(),
  //                                     predecessor_count_, owner,
  //                                     merge_offset);
  //   for (int i = 0; i < predecessors_so_far_; i++) {
  //     tagged_phi->set_input(i, merged);
  //   }
  // } else {
  //   // If the existing merged value is untagged, we look through the
  //   // per-predecessor alternative representations, and try to find tagged
  //   // representations there.
  //   int32_phi = Node::New<Int32Phi>(
  //       compilation_unit.zone(), predecessor_count_, owner, merge_offset);
  //   for (int i = 0; i < predecessors_so_far_; i++) {
  //     int32_phi->set_input(i, merged);
  //   }
  // }

  // if (unmerged->properties().value_representation() ==
  //     ValueRepresentation::kTagged ||
  //     (info && info->tagged_alternative)) {
  //   if (!tagged_phi) {
  //     // The values seen so far were untagged, but {unmerged} is tagged.
  //     tagged_phi = Node::New<TaggedPhi>(
  //         compilation_unit.zone(), predecessor_count_, owner, merge_offset);
  //     int i = 0;
  //     for (const Alternatives* alt : per_predecessor_alternatives) {
  //       tagged_phi->set_input(i, alt->tagged_alternative());
  //       i++;
  //     }
  //   }
  //   tagged_phi->set_input(predecessors_so_far_, unmerged);
  // }
  // if (merged->properties().value_representation() ==
  //         ValueRepresentation::kInt32 ||
  //     (info && info->int32_alternative)) {
  //   if (tagged_phi) {
  //     // The values seen so far were tagged, but {unmerged} is untagged.
  //     int32_phi = Node::New<Int32Phi>(
  //         compilation_unit.zone(), predecessor_count_, owner, merge_offset);
  //     int i = 0;
  //     for (const Alternatives* alt : per_predecessor_alternatives) {
  //       int32_phi->set_input(i, alt->int32_alternative());
  //       i++;
  //     }
  //   }
  //   int32_phi->set_input(predecessors_so_far_, unmerged);
  // }

  // // TODO: do something for floats.

  // result->set_tagged_alternative(tagged_phi);
  // result->set_int32_alternative(int32_phi);

  generic_phis_.push_back(result);
  return result;
}
void MergePointInterpreterFrameState::MergeLoopValue(
    MaglevCompilationUnit& compilation_unit,
    ZoneMap<int, SmiConstant*>& smi_constants, interpreter::Register owner,
    KnownNodeAspects& unmerged_aspects, ValueNode* merged, ValueNode* unmerged,
    int merge_offset, MaglevGraphBuilder* graph_builder) {
  if (v8_flags.trace_maglev_graph_building) std::cout << "MergeLoopValue " << merged << "\n";
  GenericPhi* result = merged->TryCast<GenericPhi>();
  if (result == nullptr || result->merge_offset() != merge_offset) {
    // Not a loop phi, we don't have to do anything.
    if (v8_flags.trace_maglev_graph_building) std::cout << "  Not a loop phi.\n";
    return;
  }
  DCHECK_EQ(result->owner(), owner);

  const NodeInfo* info = unmerged_aspects.TryGetInfoFor(unmerged);
  AddNodeToPhi(compilation_unit, unmerged, result, info, predecessors_so_far_,
               graph_builder);

  // This is commented because AddNodeToPhi now takes care of this.
  // if (result->has_tagged_alternative() &&
  //     result->tagged_alternative()->is_ready()) {
  //   // We need to make sure that the node we just added has a tagged
  //   // alternative.
  //   if (unmerged->Is<GenericPhi>()) {
  //     unmerged = unmerged->Cast<GenericPhi>()->tagged_alternative();
  //     if (!unmerged) {
  //       unmerged = unmerged->Cast<GenericPhi>()->int32_alternative();
  //     }
  //     DCHECK_NOT_NULL(unmerged);
  //   }
  //   if (!unmerged->is_tagged() && (!info || !info->tagged_alternative)) {
  //     if (v8_flags.trace_maglev_graph_building) std::cout << "Converting a tagged alternative\n";
  //     ValueNode* tagged = graph_builder->NonTaggedToTagged(
  //         NodeType::kUnknown, unmerged, predecessors_[predecessors_so_far_]);
  //     result->tagged_alternative()->set_input(predecessors_so_far_, tagged);
  //   }
  // }
  // if (result->has_int32_alternative() &&
  //     result->int32_alternative()->is_ready()) {
  //   // We need to make sure that the node we just added has an int32
  //   // alternative.
  //   if (unmerged->Is<GenericPhi>()) {
  //     unmerged = unmerged->Cast<GenericPhi>()->int32_alternative();
  //     if (!unmerged) {
  //       unmerged = unmerged->Cast<GenericPhi>()->tagged_alternative();
  //     }
  //     DCHECK_NOT_NULL(unmerged);
  //   }
  //   if ((unmerged->properties().value_representation() !=
  //        ValueRepresentation::kInt32) &&
  //       (!info || !info->int32_alternative)) {
  //     if (v8_flags.trace_maglev_graph_building) std::cout << "Converting a int32 alternative\n";
  //     ValueNode* as_int32 = graph_builder->FromTaggedToInt32(
  //         unmerged, predecessors_[predecessors_so_far_]);
  //     result->int32_alternative()->set_input(predecessors_so_far_, as_int32);
  //   }
  // }

  // This is commented because AddNodeToPhi now takes care of this.
  // const NodeInfo* info = unmerged_aspects.TryGetInfoFor(unmerged);
  // if (result->has_int32_alternative() || (info && info->int32_alternative)) {
  //   Int32Phi* int32_phi = result->int32_alternative();
  //   if (!int32_phi) {
  //     int32_phi = Node::New<Int32Phi>(
  //         compilation_unit.zone(), predecessor_count_, owner, merge_offset);
  //     for (int i = 0; i < predecessor_count_-1; i++) {
  //       int32_phi->set_input(i, nullptr);
  //     }
  //   }
  //   int32_phi->set_input(predecessor_count_-1, info->int32_alternative);
  // }

  // if (result->has_tagged_alternative() || (info && info->tagged_alternative))
  // {
  //   TaggedPhi* tagged_phi = result->tagged_alternative();
  //   if (!tagged_phi) {
  //     tagged_phi = Node::New<TaggedPhi>(
  //         compilation_unit.zone(), predecessor_count_, owner, merge_offset);
  //     for (int i = 0; i < predecessor_count_-1; i++) {
  //       tagged_phi->set_input(i, nullptr);
  //     }
  //   }
  //   tagged_phi->set_input(predecessor_count_-1, info->tagged_alternative);
  // }
}

ValueNode* MergePointInterpreterFrameState::NewLoopPhi(
    Zone* zone, interpreter::Register reg, int merge_offset) {
  DCHECK_EQ(predecessors_so_far_, 0);
  // Create a new loop phi, which for now is empty.
  GenericPhi* result =
      Node::New<GenericPhi>(zone, predecessor_count_, reg, merge_offset, this);
  if (v8_flags.trace_maglev_graph_building) std::cout << "LoopPhi: " << result << "\n";
  // if (v8_flags.trace_maglev_graph_building) {
  //   for (int i = 0; i < predecessor_count_; i++) {
  //     result->set_input(i, nullptr);
  //   }
  // }
  generic_phis_.push_back(result);
  return result;
}

void MergePointInterpreterFrameState::ReducePhiPredecessorCount(
    interpreter::Register owner, ValueNode* merged, int merge_offset) {
  // If the merged node is null, this is a pre-created loop header merge
  // frame with null values for anything that isn't a loop Phi.
  if (merged == nullptr) {
    DCHECK(is_unmerged_loop());
    DCHECK_EQ(predecessors_so_far_, 0);
    return;
  }

  // TODO: should I do something specific here with GenericPhis??

  Phi* result = merged->TryCast<Phi>();
  if (result != nullptr && result->merge_offset() == merge_offset) {
    // It's possible that merged == unmerged at this point since loop-phis are
    // not dropped if they are only assigned to themselves in the loop.
    DCHECK_EQ(result->owner(), owner);
    result->reduce_input_count();
  }
}
}  // namespace maglev
}  // namespace internal
}  // namespace v8
