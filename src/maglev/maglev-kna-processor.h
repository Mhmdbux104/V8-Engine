// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_KNA_PROCESSOR_H_
#define V8_MAGLEV_MAGLEV_KNA_PROCESSOR_H_

#include <type_traits>

#include "src/base/logging.h"
#include "src/maglev/maglev-basic-block.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

#define TRACE_KNA(...)                                          \
  do {                                                          \
    if (V8_UNLIKELY(v8_flags.trace_maglev_kna_processor /*&& */ \
                    /*graph_->is_tracing_enabled())*/)) {       \
      StdoutStream{} << "[kna] " << __VA_ARGS__ << std::endl;   \
    }                                                           \
  } while (false)

namespace v8 {
namespace internal {
namespace maglev {

template <typename T>
concept IsNodeT = std::is_base_of_v<Node, T>;

class RecomputeKnownNodeAspectsProcessor {
 public:
  explicit RecomputeKnownNodeAspectsProcessor(Graph* graph)
      : graph_(graph), known_node_aspects_(nullptr) {}

  void PreProcessGraph(Graph* graph) {
    known_node_aspects_ = zone()->New<KnownNodeAspects>(zone());
    fallthrough_ = true;  // Use the new KNA in the prologue block.
  }
  void PostProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    TRACE_KNA("visiting b" << block->id());
    if (block->is_exception_handler_block()) {
      // TODO(victorgomes): Figure it out the first block to throw to this node
      // and set KNA.
      TRACE_KNA("initializing empty KNA for catch block b" << block->id()
                                                           << " merge state");
      known_node_aspects_ = zone()->New<KnownNodeAspects>(zone());
    } else if (block->is_loop()) {
      // TODO(victorgomes): Can we use the KNA saved from the graph builder?
      TRACE_KNA("initializing empty KNA for loop header b" << block->id()
                                                           << " merge state");
      known_node_aspects_ = zone()->New<KnownNodeAspects>(zone());
    } else if (!fallthrough_ && !block->is_edge_split_block()) {
      DCHECK(block->has_state());
      TRACE_KNA("taking KNA from b" << block->id() << " merge state");
      known_node_aspects_ = block->state()->TakeKnownNodeAspects();
    }
    DCHECK_IMPLIES(known_node_aspects_ == nullptr,
                   block->is_edge_split_block());
    return BlockProcessResult::kContinue;
  }
  void PostProcessBasicBlock(BasicBlock* block) {}
  void PostPhiProcessing() {}

  template <IsNodeT NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    MarkPossibleSideEffect(node);
    return ProcessResult::kContinue;
  }

  ProcessResult Process(Switch* node, const ProcessingState& state) {
    for (int i = 0; i < node->size(); i++) {
      BasicBlock* block = node->targets()[i].block_ptr();
      TRACE_KNA("setting KNA to b" << block->id() << " merge state");
      block->state()->SetKnownNodeAspects(known_node_aspects_->Clone(zone()));
    }
    fallthrough_ = true;
    return ProcessResult::kContinue;
  }

  ProcessResult Process(BranchControlNode* node, const ProcessingState& state) {
    BasicBlock* far_target;
    if (node->if_true() == state.next_block()) {
      far_target = node->if_false();
    } else {
      DCHECK_EQ(node->if_false(), state.next_block());
      far_target = node->if_true();
    }
    if (far_target->is_edge_split_block()) {
      TRACE_KNA("bypassing edge split block b" << far_target->id());
      far_target = far_target->control_node()->Cast<Jump>()->target();
    }
    DCHECK(far_target->has_state());
    TRACE_KNA("setting KNA to b" << far_target->id() << " merge state");
    far_target->state()->SetKnownNodeAspects(
        known_node_aspects_->Clone(zone()));
    fallthrough_ = true;
    return ProcessResult::kContinue;
  }

  ProcessResult Process(JumpLoop* node, const ProcessingState& state) {
    TRACE_KNA("JumpLoop: cleaning kna");
    known_node_aspects_ = nullptr;
    fallthrough_ = false;
    return ProcessResult::kContinue;
  }

  ProcessResult Process(UnconditionalControlNode* node,
                        const ProcessingState& state) {
    if (node->owner()->is_edge_split_block()) {
      fallthrough_ = false;
      return ProcessResult::kContinue;
    }
    if (node->target() != state.next_block()) {
      BasicBlock* target = node->target();
      DCHECK(target->has_state());
      TRACE_KNA("setting KNA to b" << target->id() << " merge state");
      target->state()->SetKnownNodeAspects(known_node_aspects_->Clone(zone()));
      fallthrough_ = false;
    } else {
      fallthrough_ = true;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(TerminalControlNode* node,
                        const ProcessingState& state) {
    TRACE_KNA("terminal: cleaning kna");
    known_node_aspects_ = nullptr;
    fallthrough_ = false;
    return ProcessResult::kContinue;
  }

  ProcessResult Process(ControlNode* node, const ProcessingState& state) {
    UNREACHABLE();
  }

  KnownNodeAspects& known_node_aspects() {
    DCHECK_NOT_NULL(known_node_aspects_);
    return *known_node_aspects_;
  }

 private:
  Graph* graph_;
  KnownNodeAspects* known_node_aspects_;
  bool fallthrough_;  // Reuse the previous KNA.

  Zone* zone() { return graph_->zone(); }

  template <typename NodeT>
  void MarkPossibleSideEffect(NodeT* node) {
    // Don't do anything for nodes without side effects.
    if constexpr (!NodeT::kProperties.can_write()) return;

    if constexpr (IsElementsArrayWrite(Node::opcode_of<NodeT>)) {
      node->ClearElementsProperties(graph_->is_tracing_enabled(),
                                    known_node_aspects());
    } else if constexpr (!IsSimpleFieldStore(Node::opcode_of<NodeT>) &&
                         !IsTypedArrayStore(Node::opcode_of<NodeT>)) {
      // Don't change known node aspects for simple field stores. The only
      // relevant side effect on these is writes to objects which invalidate
      // loaded properties and context slots, and we invalidate these already as
      // part of emitting the store.
      node->ClearUnstableNodeAspects(graph_->is_tracing_enabled(),
                                     known_node_aspects());
    }
  }
};

#undef TRACE_KNA

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_KNA_PROCESSOR_H_
