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
#include "src/objects/js-function.h"

namespace v8::internal::maglev {

// Optimizations involving loops which cannot be done at graph building time.
// Currently mainly loop invariant code motion.
class LoopOptimizationProcessor {
 public:
  explicit LoopOptimizationProcessor(MaglevGraphBuilder* builder)
      : zone_(builder->zone()) {
    was_deoptimized_ =
        builder->compilation_unit()->feedback().deoptimized_in_hoisted_check();
  }

  ~LoopOptimizationProcessor() { DCHECK(needs_hoisting_.empty()); }

  void PreProcessGraph(Graph* graph) {}
  void PostPhiProcessing() {}

  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    current_loop_ = nullptr;
    current_block_ = block;
    checkpoint_ = nullptr;
    if (current_block_->in_loop()) {
      if (!current_block_->AlwaysExecutedInLoop()) {
        return BlockProcessResult::kSkip;
      }
      current_loop_ = current_block_->loop_header();
      loop_effects_ = current_loop_->state()->loop_effects();
      all_blocking_instructions_can_be_hoisted_ = false;
      DCHECK(needs_hoisting_.empty());
      if (loop_effects_) {
        // TODO(olivf): We should enforce loops having a unique entry block at
        // graph building time.
        if (current_loop_->predecessor_count() != 2)
          return BlockProcessResult::kSkip;
        BasicBlock* loop_entry = current_loop_->predecessor_at(0);
        if (loop_entry->successors().size() != 1) {
          return BlockProcessResult::kSkip;
        }
        // Only the first block of the loop contains unconditionally executed
        // instructions.
        guarded_ = current_block_ != current_loop_;
        // Hoisting a check out of a loop can cause it to trigger more than
        // actually needed (i.e., if the loop is executed 0 times). This could
        // lead to deoptimization loops as there is no feedback to learn here.
        // Thus, we abort this optimization if the function deoptimized
        // previously due to any hoisting.
        if (!was_deoptimized_) {
          checkpoint_ = loop_entry->control_node()->TryCast<CheckpointedJump>();
        }
        // Only when we are at the loop entry block. Check if all unstable
        // aspects clearing instructions can be hoisted out of the loop. If so,
        // mark the loop as being free of them.
        if (current_block_ == current_loop_ &&
            loop_effects_->all_unstable_aspects_clearing_known()) {
          all_blocking_instructions_can_be_hoisted_ = true;
          for (Node* n : *loop_effects_->unstable_aspects_cleared) {
            if (!n->owner()->in_loop()) continue;
            if (!n->owner()->AlwaysExecutedInLoop() || !CanHoist(n)) {
              all_blocking_instructions_can_be_hoisted_ = false;
              break;
            }
          }
          if (all_blocking_instructions_can_be_hoisted_) {
            needs_hoisting_.insert(
                loop_effects_->unstable_aspects_cleared->begin(),
                loop_effects_->unstable_aspects_cleared->end());
            loop_effects_->unstable_aspects_cleared->clear();
          } else {
            // Prevent us from checking multiple times.
            loop_effects_->unstable_aspects_cleared = {};
          }
        }
        return BlockProcessResult::kContinue;
      }
    }
    return BlockProcessResult::kSkip;
  }

  bool IsLoopPhi(Node* input) {
    if (auto phi = input->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_loop_->state()) {
        return true;
      }
    }
    return false;
  }

  template <typename NodeT>
  ProcessResult SkipNode(NodeT* node) {
    static_assert(!std::is_same<NodeT, Node>::value);
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      guarded_ = true;
    }
    return ProcessResult::kContinue;
  }

  bool CanHoist(const Node* candidate) {
    DCHECK(current_loop_ && current_loop_->is_loop());
    DCHECK(loop_effects_);

    if (candidate->properties().can_lazy_deopt() ||
        candidate->properties().can_throw()) {
      return false;
    }

    if (candidate->properties().can_eager_deopt() && !checkpoint_) {
      return false;
    }

    if (candidate->opcode() != Opcode::kCheckMapsWithMigration &&
        candidate->opcode() != Opcode::kTransitionElementsKindOrCheckMap &&
        candidate->properties().can_write()) {
      return false;
    }

    // These come from the phi untagging processor.
    if (candidate->opcode() == Opcode::kIdentity) {
      return false;
    }

    // Inputs must be live before the loop (i.e., not defined inside the loop).
    for (int i = 0; i < candidate->input_count(); ++i) {
      ValueNode* input = candidate->input_node(i);
      if (IsLoopPhi(input)) {
        return false;
      }
      if (!IsConstantNode(input->opcode())) {
        BasicBlock* in_block = input->owner();
        if (in_block->in_loop() && in_block->loop_header() == current_loop_) {
          return false;
        }
      }
    }

    return true;
  }

  template <typename NodeT>
  ProcessResult TryHoist(NodeT* candidate) {
    DCHECK(!candidate->properties().can_lazy_deopt());
    DCHECK((candidate->opcode() == Opcode::kCheckMapsWithMigration ||
            candidate->opcode() == Opcode::kTransitionElementsKindOrCheckMap ||
            !candidate->properties().can_write()));
    DCHECK(!candidate->properties().can_throw());

    auto required = needs_hoisting_.find(candidate);
    if (all_blocking_instructions_can_be_hoisted_ &&
        required != needs_hoisting_.end()) {
      needs_hoisting_.erase(required);
      DCHECK(CanHoist(candidate));
    } else if (!CanHoist(candidate)) {
      return SkipNode(candidate);
    }

    if (candidate->properties().can_eager_deopt()) {
      DCHECK_NOT_NULL(checkpoint_);
      // Update deopt info.
      candidate->SetEagerDeoptInfo(
          zone_, checkpoint_->eager_deopt_info()->top_frame(),
          candidate->eager_deopt_info()->feedback_to_update());
      candidate->eager_deopt_info()->set_reason(
          DeoptimizeReason::kHoistedCheck);
    }
    return ProcessResult::kHoist;
  }

  ProcessResult Process(LoadTaggedFieldForContextSlot* ltf,
                        const ProcessingState& state) {
    if (guarded_ || !loop_effects_) {
      return SkipNode(ltf);
    }
    ValueNode* object = ltf->object_input().node();
    auto key = std::tuple{object, ltf->offset()};
    if (!loop_effects_->may_have_aliasing_contexts &&
        !loop_effects_->may_clear_unstable_aspects() &&
        !loop_effects_->context_slot_written.count(key)) {
      return TryHoist(ltf);
    }
    return SkipNode(ltf);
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
    if (guarded_ || !loop_effects_) {
      return SkipNode(load);
    }
    if (!loop_effects_->may_clear_unstable_aspects() &&
        !loop_effects_->keys_cleared.count(name) &&
        !loop_effects_->objects_written.count(object)) {
      return TryHoist(load);
    }
    return SkipNode(load);
  }

  ProcessResult Process(TransitionElementsKindOrCheckMap* maps,
                        const ProcessingState& state) {
    if (loop_effects_ && !loop_effects_->may_clear_unstable_aspects()) {
      return TryHoist(maps);
    }
    return SkipNode(maps);
  }

  ProcessResult Process(CheckedInt32ToUint32* check,
                        const ProcessingState& state) {
    return TryHoist(check);
  }

  ProcessResult Process(CheckedSmiUntag* check, const ProcessingState& state) {
    return TryHoist(check);
  }

  ProcessResult Process(CheckMaps* maps, const ProcessingState& state) {
    if (!loop_effects_ || loop_effects_->may_clear_unstable_aspects()) {
      return SkipNode(maps);
    }
    ProcessResult res = TryHoist(maps);
    if (res == ProcessResult::kHoist) {
      // Hoisting this check could hoist it over a dependent CheckSmi.
      maps->ensure_check_heap_object();
    }
    return res;
  }

  ProcessResult Process(CheckMapsWithMigration* maps,
                        const ProcessingState& state) {
    if (!loop_effects_ || loop_effects_->may_clear_unstable_aspects()) {
      return SkipNode(maps);
    }
    ProcessResult res = TryHoist(maps);
    if (res == ProcessResult::kHoist) {
      // Hoisting this check could hoist it over a dependent CheckSmi.
      maps->ensure_check_heap_object();
    }
    return res;
  }

  ProcessResult Process(Phi* node, const ProcessingState& state) {
    return SkipNode(node);
  }

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if constexpr (!IsConstantNode(NodeBase::opcode_of<NodeT>) &&
                  IsValueNode(NodeBase::opcode_of<NodeT>)) {
      if (!guarded_ && node->properties().is_pure()) {
        return TryHoist(node);
      }
    }
    // Ensure we are not hoisting over checks.
    if (node->properties().can_eager_deopt()) {
      guarded_ = true;
    }
    return SkipNode(node);
  }

  void PostProcessGraph(Graph* graph) {}

  Zone* zone_;
  BasicBlock* current_block_;
  BasicBlock* current_loop_;
  LoopEffects* loop_effects_;
  bool all_blocking_instructions_can_be_hoisted_;
  CheckpointedJump* checkpoint_;
  bool was_deoptimized_;
  bool guarded_;
  std::unordered_set<Node*> needs_hoisting_;
};

template <typename NodeT>
constexpr bool CanBeStoreToNonEscapedObject() {
  return CanBeStoreToNonEscapedObject(NodeBase::opcode_of<NodeT>);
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
