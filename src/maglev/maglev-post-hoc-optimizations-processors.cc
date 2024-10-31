// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-post-hoc-optimizations-processors.h"

#include <optional>

#include "src/base/enum-set.h"
#include "src/base/logging.h"
#include "src/base/small-vector.h"
#include "src/flags/flags.h"
#include "src/handles/handles-inl.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-ir-inl.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

class LicmProcessor {
 public:
  void PostPhiProcessing() {}

  AssertCondition Operation2AssertCondition(Operation op) {
    switch (op) {
      case Operation::kEqual:
        return AssertCondition::kEqual;
      case Operation::kStrictEqual:
        return AssertCondition::kEqual;
      case Operation::kLessThan:
        return AssertCondition::kLessThan;
      case Operation::kLessThanOrEqual:
        return AssertCondition::kLessThanEqual;
      case Operation::kGreaterThan:
        return AssertCondition::kGreaterThan;
      case Operation::kGreaterThanOrEqual:
        return AssertCondition::kGreaterThanEqual;
      default:
        UNREACHABLE();
    }
  }

  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    DCHECK_IMPLIES(block->is_loop(),
                   loop_effects_ == block->state()->loop_effects());
    if (!block->is_loop()) {
      if (check_state_ == HoistCheckState::kNone && checkpoint_) {
        BasicBlock* pred;
        if (block->has_state()) {
          DCHECK_EQ(block->predecessor_count(), 1);
          pred = block->predecessor_at(0);
        } else {
          pred = block->predecessor();
        }
        if (IsUnconditionalControlNode(pred->control_node()->opcode())) {
          return BlockProcessResult::kContinue;
        }
        if (TryHoistControlNode(pred->control_node())) {
          return BlockProcessResult::kContinue;
        }
      }
      check_state_ = HoistCheckState::kBarrier;
    }
    return BlockProcessResult::kContinue;
  }

  bool IsLoopPhi(Node* input) {
    if (auto phi = input->TryCast<Phi>()) {
      if (phi->is_loop_phi() && phi->merge_state() == current_loop_->state()) {
        return true;
      }
    }
    return false;
  }

  bool TryHoistControlNode(ControlNode* candidate) {
    DCHECK(current_loop_ && current_loop_->is_loop());
    DCHECK(loop_effects_);

    std::vector<ValueNode*> inputs(candidate->input_count());
    // Inputs must be live before the loop (i.e., not defined inside the loop).
    for (int i = 0; i < candidate->input_count(); ++i) {
      ValueNode* input = candidate->input_node(i);
      if (IsLoopPhi(input)) {
        if (input->input_count() != 2) {
          return false;
        }
        input = input->input_node(0);
      }
      if (!IsConstantNode(input->opcode())) {
        BasicBlock* in_block = input->owner();
        if (in_block->in_loop() && in_block->loop_header() == current_loop_) {
          return false;
        }
      }
      inputs[i] = input;
    }

    switch (candidate->opcode()) {
      case Opcode::kBranchIfInt32Compare: {
        auto check = NodeBase::New<CheckInt32Condition>(
            zone_, 2,
            Operation2AssertCondition(
                candidate->Cast<BranchIfInt32Compare>()->operation()),
            DeoptimizeReason::kHoistedCheck);
        check->set_input(0, inputs[0]);
        check->set_input(1, inputs[1]);
        check->SetEagerDeoptInfo(zone_,
                                 checkpoint_->eager_deopt_info()->top_frame());
        pending_check_ = check;
        check_state_ = HoistCheckState::kPending;
        return true;
      }
      default:
        break;
    }

    return false;
  }

  void HoistCheck() {
    DCHECK_EQ(check_state_, HoistCheckState::kPending);
    DCHECK_NOT_NULL(pending_check_);
    check_state_ = HoistCheckState::kNone;
    current_loop_->predecessor_at(0)->nodes().Add(pending_check_);
    pending_check_ = nullptr;
  }

  template <typename NodeT>
  ProcessResult TryHoist(NodeT* candidate) {
    static_assert(!NodeT::kProperties.can_lazy_deopt() &&
                  !NodeT::kProperties.can_write() &&
                  !NodeT::kProperties.can_throw());
    DCHECK(current_loop_ && current_loop_->is_loop());
    DCHECK(loop_effects_);

    // Reading instructions must not be hoisted over checks.
    // Allow LoadTaggedFieldForContextSlot since we don't have context loads
    // depending on checks (i.e., the size of the context is static and the
    // contents are always boxed).
    constexpr bool can_hoist_over_checks =
        Node::opcode_of<NodeT> == Opcode::kLoadTaggedFieldForContextSlot ||
        Node::opcode_of<NodeT> == Opcode::kCheckMaps;
    if constexpr (!can_hoist_over_checks && NodeT::kProperties.can_read()) {
      if (check_state_ == HoistCheckState::kBarrier &&
          candidate->properties().can_read()) {
        return SkipInstruction(candidate);
      }
    }

    // Inputs must be live before the loop (i.e., not defined inside the loop).
    for (int i = 0; i < candidate->input_count(); ++i) {
      ValueNode* input = candidate->input_node(i);
      if (IsLoopPhi(input)) return SkipInstruction(candidate);
      if (!IsConstantNode(input->opcode())) {
        BasicBlock* in_block = input->owner();
        if (in_block->in_loop() && in_block->loop_header() == current_loop_) {
          return SkipInstruction(candidate);
        }
      }
    }

    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      if (!checkpoint_) {
        return SkipInstruction(candidate);
      }
      // Update deopt info.
      candidate->SetEagerDeoptInfo(
          zone_, checkpoint_->eager_deopt_info()->top_frame(),
          candidate->eager_deopt_info()->feedback_to_update());
      candidate->eager_deopt_info()->set_reason(
          DeoptimizeReason::kHoistedCheck);
    }

    if (check_state_ == HoistCheckState::kPending) {
      HoistCheck();
    }

    return ProcessResult::kHoist;
  }

  ProcessResult Process(LoadTaggedFieldForContextSlot* ltf,
                        const ProcessingState& state) {
    DCHECK(loop_effects_);
    ValueNode* object = ltf->object_input().node();
    auto key = std::tuple{object, ltf->offset()};
    if (!loop_effects_->may_have_aliasing_contexts &&
        !loop_effects_->unstable_aspects_cleared &&
        !loop_effects_->context_slot_written.count(key)) {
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
    if (loop_effects_ && !loop_effects_->unstable_aspects_cleared &&
        !loop_effects_->keys_cleared.count(name) &&
        !loop_effects_->objects_written.count(object)) {
      return TryHoist(load);
    }
    return SkipInstruction(load);
  }

  ProcessResult SkipInstruction(Node* node) {
    if (node->properties().can_eager_deopt()) {
      check_state_ = HoistCheckState::kBarrier;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckMaps* check, const ProcessingState& state) {
    if (loop_effects_ && !loop_effects_->unstable_aspects_cleared) {
      ProcessResult res = TryHoist(check);
      if (res == ProcessResult::kHoist) {
        check->ensure_check_heap_object();
      }
      return res;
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
        if (loop_effects_ &&
            (!NodeT::kProperties.can_read() || !loop_effects_->any_write)) {
          return TryHoist(node);
        }
      } else {
        return SkipInstruction(node);
      }
    }
    return ProcessResult::kContinue;
  }

  void PostProcessGraph(Graph* graph) {}

  struct LoopInfo {
    BasicBlock* loop;
    std::optional<ControlNode*> checks;
    const LoopEffects* effects;
  };
  std::unordered_map<BasicBlock*, LoopInfo> applicable;

  LicmProcessor(Zone* zone, BasicBlock* current_loop,
                const LoopEffects* loop_effects, CheckpointedJump* checkpoint)
      : current_loop_(current_loop),
        loop_effects_(loop_effects),
        checkpoint_(checkpoint),
        zone_(zone) {}

  enum class HoistCheckState {
    kNone,
    kPending,
    kBarrier,
  };
  Node* pending_check_ = nullptr;
  HoistCheckState check_state_ = HoistCheckState::kNone;
  BasicBlock* current_loop_;
  const LoopEffects* loop_effects_;
  CheckpointedJump* checkpoint_;
  Zone* zone_;
};

void LoopOptimizationProcessor::ProcessGraph(Graph* graph) {
  for (BasicBlock* bb : *graph) {
    // For hoisting an instruction we need a unique loop entry block.
    // TODO(olivf): We should enforce loops having a unique entry block at
    // graph building time.
    if (bb->is_loop() && !bb->state()->is_resumable_loop() &&
        bb->state()->loop_effects() && bb->predecessor_count() == 2 &&
        bb->predecessor_at(0)->successors().size() == 1) {
      BasicBlock* cur = bb;
      const LoopEffects* effects = bb->state()->loop_effects();
      if (!effects) continue;
      // Hoisting a check out of a loop can cause it to trigger more than
      // actually needed (i.e., if the loop is executed 0 times). This could
      // lead to deoptimization loops as there is no feedback to learn here.
      // Thus, we abort this optimization if the function deoptimized
      // previously.
      CheckpointedJump* checkpoint = nullptr;
      if (!was_deoptimized) {
        checkpoint =
            bb->predecessor_at(0)->control_node()->TryCast<CheckpointedJump>();
      }
      GraphProcessor<LicmProcessor> licm(builder_->zone(), bb, effects,
                                         checkpoint);
      licm.ProcessBasicBlock(cur);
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
            // As soon as we have controlflow in the loop we stop hoisting.
            // TODO(olivf): Implement hoisting over inner control-flow.
            if (succ1->in_loop() && succ1->loop_header() == bb &&
                !succ2->in_loop()) {
              next = succ1;
            } else if (succ2->in_loop() && succ2->loop_header() == bb &&
                       !succ1->in_loop()) {
              next = succ2;
            } else if (succ1->in_loop() && succ1->loop_header() == bb &&
                       succ2->in_loop() && succ2->loop_header() == bb) {
              if (succ1->successors().size() == 1 &&
                  succ2->successors().size() == 1 &&
                  succ1->successors().at(0) == succ2->successors().at(1) &&
                  succ1->successors().at(0)->in_loop() &&
                  succ1->successors().at(0)->loop_header() == bb) {
                next = succ1->successors().at(0);
              }
            }
            break;
          }
          default:
            break;
        }
        if (next && !next->is_loop()) {
          licm.ProcessBasicBlock(next);
          cur = next;
        } else {
          break;
        }
      }
    }
  }
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
