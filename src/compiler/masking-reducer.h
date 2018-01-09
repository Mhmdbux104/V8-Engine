// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_MASKING_REDUCER_H_
#define V8_COMPILER_MASKING_REDUCER_H_

#include "src/base/compiler-specific.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/node-aux-data.h"
#include "src/globals.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class CommonOperatorBuilder;
class MachineOperatorBuilder;
class JSGraph;

class V8_EXPORT_PRIVATE MaskingReducer final
    : public NON_EXPORTED_BASE(AdvancedReducer) {
 public:
  MaskingReducer(Editor* editor, JSGraph* js_graph,
                 Handle<SharedFunctionInfo> shared_info, Zone* zone);

  const char* reducer_name() const override { return "MaskingReducer"; }

  Reduction Reduce(Node* node) final;

 private:
  Node* dead() const { return dead_; }
  Graph* graph() const;
  JSGraph* jsgraph() const { return jsgraph_; }
  CommonOperatorBuilder* common() const;
  MachineOperatorBuilder* machine() const;
  bool TryGetNewBranchCondition(Node* node, Node** condition,
                                bool* is_true_branch);
  Reduction ReduceEffectPhi(Node* node);
  Reduction ReduceStart(Node* node);
  Reduction ReduceLoad(Node* node);
  Reduction ReduceDeoptimizeIf(Node* node);
  Reduction ReduceDeoptimizeUnless(Node* node);
  void MaskLoad(Node* load, Node* mask);
  void MaskCall(Node* call, Node* mask);
  void MaskReturn(Node* call, Node* mask);

  Reduction ApplyFalseBranchMask(Node* node, Node* mask, Node* condition);
  Reduction ApplyTrueBranchMask(Node* node, Node* mask, Node* condition);
  static Node* NoNode() { return nullptr; }

  JSGraph* const jsgraph_;
  Node* dead_;
  Node* replacement_placeholder_;
  Node* global_bit_address_;
  NodeAuxData<Node*, NoNode> mask_;
  Handle<SharedFunctionInfo> shared_info_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_MASKING_REDUCER_H_
