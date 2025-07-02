// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_GRAPH_OPTIMIZER_H_
#define V8_MAGLEV_MAGLEV_GRAPH_OPTIMIZER_H_

#include "src/base/logging.h"
#include "src/maglev/maglev-basic-block.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"
#include "src/maglev/maglev-reducer.h"

namespace v8 {
namespace internal {
namespace maglev {

class MaglevGraphOptimizer {
 public:
  explicit MaglevGraphOptimizer(Graph* graph);

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  void PostProcessBasicBlock(BasicBlock* block) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

#define DECLARE_PROCESS(NodeT) \
  ProcessResult Process(NodeT* node, const ProcessingState& state);
  NODE_BASE_LIST(DECLARE_PROCESS)
#undef DECLARE_PROCESS

  KnownNodeAspects& known_node_aspects() { return empty_known_node_aspects_; }

  DeoptFrame GetDeoptFrameForEagerDeopt() {
    return current_node()->eager_deopt_info()->top_frame();
  }

 private:
  MaglevReducer<MaglevGraphOptimizer> reducer_;

  // TODO(victorgomes): To improve this!
  KnownNodeAspects empty_known_node_aspects_;

  Node* current_node_;

  class CurrentNodeScope {
   public:
    CurrentNodeScope(MaglevGraphOptimizer* opt, Node* node) : opt_(opt) {
      opt->current_node_ = node;
    }
    ~CurrentNodeScope() { opt_->current_node_ = nullptr; }

   private:
    MaglevGraphOptimizer* opt_;
  };

  Node* current_node() const {
    CHECK_NOT_NULL(current_node_);
    return current_node_;
  }

  ValueNode* GetInputAt(int index) {
    CHECK_NOT_NULL(current_node_);
    DCHECK_LT(index, current_node()->input_count());
    return current_node()->input(index).node();
  }

  ProcessResult ReplaceWith(ValueNode* node);
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_GRAPH_OPTIMIZER_H_
