// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_POST_HOC_OPTIMIZATIONS_PROCESSORS_H_
#define V8_MAGLEV_MAGLEV_POST_HOC_OPTIMIZATIONS_PROCESSORS_H_

#include <type_traits>

#include "absl/container/flat_hash_map.h"
#include "src/compiler/heap-refs.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-graph-builder.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"
#include "src/objects/js-function.h"

namespace v8::internal::maglev {

// Optimizations involving loops which cannot be done at graph building time.
// Currently mainly loop invariant code motion.
class LoopOptimizationProcessor {
 public:
  explicit LoopOptimizationProcessor(MaglevGraphBuilder* builder)
      : zone(builder->zone()) {
    was_deoptimized = builder->compilation_unit()
                          ->feedback()
                          .deopted_in_hoisted_instruction();
  }

  void PreProcessGraph(Graph* graph) {
    for (BasicBlock* bb : *graph) {
      // For hoisting an instruction we need a unique loop entry block.
      // TODO(olivf): We should enforce loops having a unique entry block at
      // graph building time.
      if (bb->is_loop() && !bb->state()->is_resumable_loop() &&
          bb->state()->loop_effects() && bb->predecessor_count() == 2 &&
          bb->predecessor_at(0)->successors().size() == 1) {
        bool after_check = false;
        BasicBlock* cur = bb;
        const LoopEffects* effects = bb->state()->loop_effects();
        applicable[cur] = LoopInfo{bb, after_check, effects};
        while (true) {
          BasicBlock* next = nullptr;
          switch (cur->successors().size()) {
            case 0:
              break;
            case 1: {
              BasicBlock* succ = cur->successors().at(0);
              if (succ->in_loop()) {
                next = succ;
              }
              break;
            }
            case 2: {
              BasicBlock* succ1 = cur->successors().at(0);
              BasicBlock* succ2 = cur->successors().at(1);
              after_check = true;
              // As soon as we have controlflow in the loop we stop hoisting.
              // TODO(olivf): This might be a follow-up optimization
              // opportunity.
              if (succ1->in_loop() && !succ2->in_loop()) {
                next = succ1;
              } else if (succ2->in_loop() && !succ1->in_loop()) {
                next = succ2;
              }
              break;
            }
            default:
              break;
          }
          if (next && !next->is_loop()) {
            cur = next;
            applicable[cur] = LoopInfo{bb, after_check, effects};
          } else {
            break;
          }
        }
      }
    }
  }
  void PostPhiProcessing() {}

  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    loop_effects = nullptr;
    auto it = applicable.find(block);
    if (it != applicable.end()) {
      current_loop = it->second.loop;
      loop_effects = it->second.effects;
      after_check = it->second.after_check;
      // Hoisting a check out of a loop can cause it to trigger more than
      // actually needed (i.e., if the loop is executed 0 times). This could
      // lead to deoptimization loops as there is no feedback to learn here.
      // Thus, we abort this optimization if the function deoptimized
      // previously.
      if (was_deoptimized) {
        checkpoint = nullptr;
      } else {
        checkpoint = current_loop->predecessor_at(0)
                         ->control_node()
                         ->TryCast<CheckpointedJump>();
      }
      return BlockProcessResult::kContinue;
    }
    return BlockProcessResult::kSkip;
  }

  bool IsLoopPhi(Node* input) {
    if (auto phi = input->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_loop->state()) {
        return true;
      }
    }
    return false;
  }

  template <typename NodeT>
  ProcessResult TryHoist(NodeT* candidate) {
    static_assert(!NodeT::kProperties.can_lazy_deopt() &&
                  !NodeT::kProperties.can_write() &&
                  !NodeT::kProperties.can_throw());
    DCHECK(current_loop && current_loop->is_loop());
    DCHECK(loop_effects);

    // Reading instructions must not be hoisted over checks.
    // Allow LoadTaggedFieldForContextSlot since we don't have context loads
    // depending on checks (i.e., the size of the context is static and the
    // contents are always boxed).
    if constexpr (Node::opcode_of<NodeT> !=
                      Opcode::kLoadTaggedFieldForContextSlot &&
                  NodeT::kProperties.can_read()) {
      if (after_check && candidate->properties().can_read()) {
        return SkipInstruction(candidate);
      }
    }

    // Inputs must be live before the loop (i.e., not defined inside the loop).
    for (int i = 0; i < candidate->input_count(); ++i) {
      ValueNode* input = candidate->input_node(i);
      if (IsLoopPhi(input)) return SkipInstruction(candidate);
      if (!IsConstantNode(input->opcode())) {
        BasicBlock* in_block = input->owner();
        if (in_block->in_loop() && in_block->loop_header() == current_loop) {
          return SkipInstruction(candidate);
        }
      }
    }

    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      if (!checkpoint) {
        return SkipInstruction(candidate);
      }
      // Update deopt info.
      candidate->SetEagerDeoptInfo(
          zone, checkpoint->eager_deopt_info()->top_frame(),
          candidate->eager_deopt_info()->feedback_to_update());
      candidate->eager_deopt_info()->set_reason(
          DeoptimizeReason::kHoistedCheck);
    }

    return ProcessResult::kHoist;
  }

  ProcessResult Process(LoadTaggedFieldForContextSlot* ltf,
                        const ProcessingState& state) {
    DCHECK(loop_effects);
    ValueNode* object = ltf->object_input().node();
    auto key = std::tuple{object, ltf->offset()};
    if (!loop_effects->may_have_aliasing_contexts &&
        !loop_effects->unstable_aspects_cleared &&
        !loop_effects->context_slot_written.count(key)) {
      return TryHoist(ltf);
    }
    return SkipInstruction(ltf);
  }

  ProcessResult Process(LoadTaggedFieldForProperty* ltf,
                        const ProcessingState& state) {
    return ProcessNamedLoad(ltf, ltf->object_input().node(), ltf->name());
  }

  ProcessResult Process(StringLength* len, const ProcessingState& state) {
    return ProcessNamedLoad(
        len, len->object_input().node(),
        KnownNodeAspects::LoadedPropertyMapKey::StringLength());
  }

  ProcessResult Process(LoadTypedArrayLength* len,
                        const ProcessingState& state) {
    return ProcessNamedLoad(
        len, len->receiver_input().node(),
        KnownNodeAspects::LoadedPropertyMapKey::TypedArrayLength());
  }

  template <typename NodeT>
  ProcessResult ProcessNamedLoad(NodeT* load, ValueNode* object,
                                 KnownNodeAspects::LoadedPropertyMapKey name) {
    DCHECK(!load->properties().can_deopt());
    if (loop_effects && !loop_effects->unstable_aspects_cleared &&
        !loop_effects->keys_cleared.count(name) &&
        !loop_effects->objects_written.count(object)) {
      return TryHoist(load);
    }
    return SkipInstruction(load);
  }

  ProcessResult SkipInstruction(Node* node) {
    if (node->properties().can_eager_deopt()) {
      after_check = true;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckMaps* check, const ProcessingState& state) {
    if (loop_effects && !loop_effects->unstable_aspects_cleared) {
      return TryHoist(check);
    }
    return SkipInstruction(check);
  }

  ProcessResult Process(Phi* phi, const ProcessingState& state) {
    return ProcessResult::kContinue;
  }

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if constexpr (!IsConstantNode(Node::opcode_of<NodeT>) &&
                  !IsControlNode(Node::opcode_of<NodeT>)) {
      if constexpr (NodeT::kProperties.can_participate_in_licm()) {
        if (loop_effects &&
            !NodeT::kProperties.can_read()  // || !loop_effects->any_write)
        ) {
          return TryHoist(node);
        }
      } else {
        return SkipInstruction(node);
      }
    }
    return ProcessResult::kContinue;
  }

  void PostProcessGraph(Graph* graph) {}

  Zone* zone;

  struct LoopInfo {
    BasicBlock* loop;
    bool after_check;
    const LoopEffects* effects;
  };
  absl::flat_hash_map<BasicBlock*, LoopInfo> applicable;

  BasicBlock* current_loop;
  CheckpointedJump* checkpoint;
  bool has_checkpoint;
  const LoopEffects* loop_effects = nullptr;
  bool was_deoptimized;
  bool after_check;
};

template <typename NodeT>
constexpr bool CanBeStoreToNonEscapedObject() {
  return std::is_same_v<NodeT, StoreMap> ||
         std::is_same_v<NodeT, StoreTaggedFieldWithWriteBarrier> ||
         std::is_same_v<NodeT, StoreTaggedFieldNoWriteBarrier> ||
         std::is_same_v<NodeT, StoreTrustedPointerFieldWithWriteBarrier> ||
         std::is_same_v<NodeT, StoreFloat64>;
}

class AnyUseMarkingProcessor {
 public:
  void PreProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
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
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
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
