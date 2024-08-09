// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_POST_HOC_OPTIMIZATIONS_PROCESSORS_H_
#define V8_MAGLEV_MAGLEV_POST_HOC_OPTIMIZATIONS_PROCESSORS_H_

#include "src/compiler/heap-refs.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-graph-builder.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

namespace v8::internal::maglev {

template <typename NodeT>
constexpr bool CanBeStoreToNonEscapedObject() {
  return std::is_same_v<NodeT, StoreMap> ||
         std::is_same_v<NodeT, StoreTaggedFieldWithWriteBarrier> ||
         std::is_same_v<NodeT, StoreTaggedFieldNoWriteBarrier> ||
         std::is_same_v<NodeT, StoreTrustedPointerFieldWithWriteBarrier> ||
         std::is_same_v<NodeT, StoreFloat64>;
}

class LoopOptimizationProcessor {
 public:
  explicit LoopOptimizationProcessor(MaglevGraphBuilder* builder)
      : builder(builder), broker(builder->broker()), zone(builder->zone()) {}

  void PreProcessGraph(Graph* graph) {
    int fp = 3;
    BasicBlock* cur;
    std::stack<BasicBlock*> todo({*graph->begin()});
    // Pushing forward the loop_entry_known_node_aspects_ breadth first.
    // Currently no fixed-point computation is needed because we do not merge
    // into pre-computed loop entry states.
    while (!todo.empty()) {
      cur = todo.top();
      todo.pop();
      KnownNodeAspects* cur_kna = nullptr;
      auto it = merged_known_node_aspects.find(cur);
      if (it != merged_known_node_aspects.end()) {
        cur_kna = it->second;
      } else if (cur->is_loop()) {
        cur_kna = cur->state()->loop_entry_known_node_aspects_;
      }
      if (cur_kna) {
        for (BasicBlock* succ : cur->successors()) {
          if (!(succ->is_loop() && cur->control_node()->Is<JumpLoop>() &&
                --fp <= 0)) {
            todo.push(succ);
          }
          auto it = merged_known_node_aspects.find(succ);
          if (it != merged_known_node_aspects.end()) {
            // TODO check for fixed-point
            it->second->Merge(*cur_kna, zone);
          } else {
            if (succ->is_loop()) {
              succ->state()->loop_entry_known_node_aspects_->Merge(*cur_kna,
                                                                   zone);
              merged_known_node_aspects[succ] =
                  succ->state()->loop_entry_known_node_aspects_;
            } else {
              merged_known_node_aspects[succ] = cur_kna->Clone(zone);
            }
          }
        }
      }
    }
  }

  void PreProcessBasicBlock(BasicBlock* block) {
    auto it = merged_known_node_aspects.find(block);
    if (it != merged_known_node_aspects.end()) {
      known_node_aspects = it->second;
    } else {
      if (block->is_loop()) {
        known_node_aspects = block->state()->loop_entry_known_node_aspects_;
      } else {
        known_node_aspects = nullptr;
      }
    }
    current_block = block;
  }

  void PostPhiProcessing() {}

  ProcessResult ProcessPhi(Phi* phi) {
    if (!known_node_aspects || !phi->is_loop_phi())
      return ProcessResult::kContinue;
    if (NodeInfo* info = known_node_aspects->TryGetInfoFor(phi)) {
      if (!NodeTypeIs(phi->type(), info->type())) {
        phi->combine_type(info->type());
      }
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckedSmiUntag* ut, const ProcessingState& state) {
    if (auto p = ut->input().node()->TryCast<Phi>()) {
      if (NodeTypeIs(p->type(), NodeType::kSmi)) {
        ut->OverwriteWith(Opcode::kUnsafeSmiUntag);
      }
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadTaggedFieldForContextSlot* ltf,
                        const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    ValueNode* object = ltf->object_input().node();
    auto key = std::tuple{object, ltf->offset()};
    auto it = known_node_aspects->loaded_context_slots.find(key);
    if (it != known_node_aspects->loaded_context_slots.end()) {
      ltf->change_input(0, it->second);
      ltf->OverwriteWith<Identity>();
      return ProcessResult::kContinue;
    }
    if (auto phi = object->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_block->state()) {
        return ProcessResult::kContinue;
      }
    }
    if (current_block->is_loop() && current_block->state()->loop_effects_ &&
        known_node_aspects->may_have_aliasing_contexts !=
            KnownNodeAspects::ContextSlotLoadsAlias::Yes &&
        !current_block->state()->loop_effects_->unstable_aspects_cleared &&
        !current_block->state()->loop_effects_->context_slot_written.count(
            key)) {
      if (current_block->predecessor_count() == 2) {
        for (Node* n : current_block->nodes()) {
          if (n == ltf) break;
          if (n == object) {
            return ProcessResult::kContinue;
          }
          if (n->properties().can_deopt()) {
            return ProcessResult::kContinue;
          }
        }
        return ProcessResult::kHoist;
      }
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadTaggedFieldForProperty* ltf,
                        const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    return ProcessNamedLoad(ltf, ltf->object_input().node(), ltf->name());
  }

  ProcessResult Process(LoadNamedGeneric* lng, const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    return ProcessNamedLoad(lng, lng->object_input().node(), lng->name());
  }

  ProcessResult Process(StringLength* len, const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    return ProcessNamedLoad(
        len, len->object_input().node(),
        KnownNodeAspects::LoadedPropertyMapKey::StringLength());
  }

  ProcessResult Process(LoadTypedArrayLength* len,
                        const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    return ProcessNamedLoad(
        len, len->receiver_input().node(),
        KnownNodeAspects::LoadedPropertyMapKey::TypedArrayLength());
  }

  ProcessResult ProcessNamedLoad(Node* load, ValueNode* object,
                                 KnownNodeAspects::LoadedPropertyMapKey name) {
    auto it = known_node_aspects->loaded_properties.find(name);
    if (it != known_node_aspects->loaded_properties.end()) {
      auto val = it->second.find(object);
      if (val != it->second.end()) {
        load->change_input(0, val->second);
        load->OverwriteWith<Identity>();
        return ProcessResult::kContinue;
      }
    }
    if (auto phi = object->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_block->state()) {
        return ProcessResult::kContinue;
      }
    }
    if (!load->properties().can_deopt() && current_block->is_loop() &&
        current_block->state()->loop_effects_ &&
        !current_block->state()->loop_effects_->unstable_aspects_cleared &&
        !current_block->state()->loop_effects_->keys_cleared.count(name) &&
        !current_block->state()->loop_effects_->objects_written.count(object)) {
      if (current_block->predecessor_count() == 2) {
        for (Node* n : current_block->nodes()) {
          if (n == load) break;
          if (n == object) {
            return ProcessResult::kContinue;
          }
          if (n->properties().can_deopt()) {
            return ProcessResult::kContinue;
          }
        }
        return ProcessResult::kHoist;
      }
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckMaps* maps, const ProcessingState& state) {
    if (!known_node_aspects) return ProcessResult::kContinue;
    // TODO(olivf): Needs some back-off to avoid deopt loops.
    ValueNode* object = maps->receiver_input().node();
    if (NodeInfo* info = known_node_aspects->TryGetInfoFor(object)) {
      if (info->possible_maps_are_known()) {
        if (maps->maps().contains(info->possible_maps())) {
          return ProcessResult::kRemove;
        }
      }
    }
    if (auto phi = object->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_block->state()) {
        return ProcessResult::kContinue;
      }
    }
    if (current_block->is_loop() && current_block->state()->loop_effects_ &&
        !current_block->state()->loop_effects_->unstable_aspects_cleared) {
      if (current_block->predecessor_count() == 2) {
        for (Node* n : current_block->nodes()) {
          if (n == maps) break;
          if (n == object) {
            return ProcessResult::kContinue;
          }
        }
        if (auto j = current_block->predecessor_at(0)
                         ->control_node()
                         ->TryCast<CheckpointedJump>()) {
          maps->SetEagerDeoptInfo(
              zone, j->eager_deopt_info()->top_frame(),
              maps->eager_deopt_info()->feedback_to_update());
        } else {
          return ProcessResult::kContinue;
        }
        return ProcessResult::kHoist;
      }
    }
    return ProcessResult::kContinue;
  }

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    return ProcessResult::kContinue;
  }

  void PostProcessGraph(Graph* graph) {}

  std::unordered_map<BasicBlock*, KnownNodeAspects*> merged_known_node_aspects;
  KnownNodeAspects* known_node_aspects = nullptr;

  MaglevGraphBuilder* builder;
  compiler::JSHeapBroker* broker;
  Zone* zone;
  BasicBlock* current_block;
};

class AnyUseMarkingProcessor {
 public:
  void PreProcessGraph(Graph* graph) {}
  void PreProcessBasicBlock(BasicBlock* block) {}
  void PostPhiProcessing() {}

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if constexpr (IsValueNode(Node::opcode_of<NodeT>) &&
                  (!NodeT::kProperties.is_required_when_unused() ||
                   std::is_same_v<ArgumentsElements, NodeT>)) {
      if (!node->is_used()) {
        if (!node->unused_inputs_were_visited()) {
          DropInputUses(node);
        }
        return ProcessResult::kRemove;
      }
    }

    if constexpr (CanBeStoreToNonEscapedObject<NodeT>()) {
      if (node->input(0).node()->template Is<InlinedAllocation>()) {
        stores_to_allocations_.push_back(node);
      }
    }

    return ProcessResult::kContinue;
  }

#ifdef DEBUG
  ProcessResult Process(Dead* node, const ProcessingState& state) {
    UNREACHABLE();
  }
#endif  // DEBUG

  void PostProcessGraph(Graph* graph) {
    RunEscapeAnalysis(graph);
    DropUseOfValueInStoresToCapturedAllocations();
  }

 private:
  std::vector<Node*> stores_to_allocations_;

  void EscapeAllocation(Graph* graph, InlinedAllocation* alloc,
                        Graph::SmallAllocationVector& deps) {
    if (alloc->HasBeenAnalysed() && alloc->HasEscaped()) return;
    alloc->SetEscaped();
    for (auto dep : deps) {
      EscapeAllocation(graph, dep,
                       graph->allocations_escape_map().find(dep)->second);
    }
  }

  void VerifyEscapeAnalysis(Graph* graph) {
#ifdef DEBUG
    for (auto it : graph->allocations_escape_map()) {
      auto alloc = it.first;
      DCHECK(alloc->HasBeenAnalysed());
      if (alloc->HasEscaped()) {
        for (auto dep : it.second) {
          DCHECK(dep->HasEscaped());
        }
      }
    }
#endif  // DEBUG
  }

  void RunEscapeAnalysis(Graph* graph) {
    for (auto it : graph->allocations_escape_map()) {
      auto alloc = it.first;
      if (alloc->HasBeenAnalysed()) continue;
      // Check if all its uses are non escaping.
      if (alloc->IsEscaping()) {
        // Escape this allocation and all its dependencies.
        EscapeAllocation(graph, alloc, it.second);
      } else {
        // Try to capture the allocation. This can still change if a escaped
        // allocation has this value as one of its dependencies.
        alloc->SetElided();
      }
    }
    // Check that we've reached a fixpoint.
    VerifyEscapeAnalysis(graph);
  }

  void DropUseOfValueInStoresToCapturedAllocations() {
    for (Node* node : stores_to_allocations_) {
      InlinedAllocation* alloc =
          node->input(0).node()->Cast<InlinedAllocation>();
      // Since we don't analyze if allocations will escape until a fixpoint,
      // this could drop an use of an allocation and turn it non-escaping.
      if (alloc->HasBeenElided()) {
        // Skip first input.
        for (int i = 1; i < node->input_count(); i++) {
          DropInputUses(node->input(i));
        }
      }
    }
  }

  void DropInputUses(Input& input) {
    ValueNode* input_node = input.node();
    if (input_node->properties().is_required_when_unused() &&
        !input_node->Is<ArgumentsElements>())
      return;
    input_node->remove_use();
    if (!input_node->is_used() && !input_node->unused_inputs_were_visited()) {
      DropInputUses(input_node);
    }
  }

  void DropInputUses(ValueNode* node) {
    for (Input& input : *node) {
      DropInputUses(input);
    }
    DCHECK(!node->properties().can_eager_deopt());
    DCHECK(!node->properties().can_lazy_deopt());
    node->mark_unused_inputs_visited();
  }
};

class DeadNodeSweepingProcessor {
 public:
  explicit DeadNodeSweepingProcessor(MaglevCompilationInfo* compilation_info) {
    if (V8_UNLIKELY(compilation_info->has_graph_labeller())) {
      labeller_ = compilation_info->graph_labeller();
    }
  }

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  void PreProcessBasicBlock(BasicBlock* block) {}
  void PostPhiProcessing() {}

  ProcessResult Process(AllocationBlock* node, const ProcessingState& state) {
    // Note: this need to be done before ValueLocationConstraintProcessor, since
    // it access the allocation offsets.
    int size = 0;
    for (auto alloc : node->allocation_list()) {
      if (alloc->HasEscaped()) {
        alloc->set_offset(size);
        size += alloc->size();
      }
    }
    // ... and update its size.
    node->set_size(size);
    // If size is zero, then none of the inlined allocations have escaped, we
    // can remove the allocation block.
    if (size == 0) return ProcessResult::kRemove;
    return ProcessResult::kContinue;
  }

  ProcessResult Process(InlinedAllocation* node, const ProcessingState& state) {
    // Remove inlined allocation that became non-escaping.
    if (!node->HasEscaped()) {
      if (v8_flags.trace_maglev_escape_analysis) {
        std::cout << "* Removing allocation node "
                  << PrintNodeLabel(labeller_, node) << std::endl;
      }
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if constexpr (IsValueNode(Node::opcode_of<NodeT>) &&
                  (!NodeT::kProperties.is_required_when_unused() ||
                   std::is_same_v<ArgumentsElements, NodeT>)) {
      if (!node->is_used()) {
        return ProcessResult::kRemove;
      }
      return ProcessResult::kContinue;
    }

    if constexpr (CanBeStoreToNonEscapedObject<NodeT>()) {
      if (InlinedAllocation* object =
              node->input(0).node()->template TryCast<InlinedAllocation>()) {
        if (!object->HasEscaped()) {
          if (v8_flags.trace_maglev_escape_analysis) {
            std::cout << "* Removing store node "
                      << PrintNodeLabel(labeller_, node) << " to allocation "
                      << PrintNodeLabel(labeller_, object) << std::endl;
          }
          return ProcessResult::kRemove;
        }
      }
    }
    return ProcessResult::kContinue;
  }

 private:
  MaglevGraphLabeller* labeller_ = nullptr;
};

}  // namespace v8::internal::maglev

#endif  // V8_MAGLEV_MAGLEV_POST_HOC_OPTIMIZATIONS_PROCESSORS_H_
