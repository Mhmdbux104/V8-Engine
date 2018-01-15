// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BRANCH_LOAD_MASKING_H_
#define V8_COMPILER_BRANCH_LOAD_MASKING_H_

#include "src/base/compiler-specific.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/node-aux-data.h"
#include "src/globals.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class BasicBlock;
struct BlockEffectAndMask;
struct BlockPosition;
class CommonOperatorBuilder;
class JSGraph;
class MachineOperatorBuilder;
struct MaskingReductionState;
class Schedule;
class SourcePositionTable;

class V8_EXPORT_PRIVATE BranchLoadMasking {
 public:
  BranchLoadMasking(JSGraph* graph, Schedule* schedule, Zone* temp_zone,
                    SourcePositionTable* source_positions);
  void Run();

 private:
  Isolate* isolate() const;
  JSGraph* jsgraph() const { return js_graph_; }
  Graph* graph() const;
  Schedule* schedule() const { return schedule_; }
  Zone* temp_zone() const { return temp_zone_; }
  CommonOperatorBuilder* common() const;
  MachineOperatorBuilder* machine() const;

  void ProcessNode(BlockPosition* pos, MaskingReductionState* state);
  void ProcessControlNode(BlockPosition* pos, MaskingReductionState* state);
  void UpdateMaskAtBlockStart(ZoneVector<BlockEffectAndMask>* block_effect_mask,
                              BlockPosition* pos, MaskingReductionState* state,
                              NodeVector* inputs_buffer);
  void CreateAndSetMaskPhi(ZoneVector<BlockEffectAndMask>* block_effect_mask,
                           BlockPosition* pos, MaskingReductionState* state,
                           NodeVector* inputs_buffer);
  void UpdateMaskPhi(Node* mask_phi,
                     ZoneVector<BlockEffectAndMask>* block_effect_mask,
                     BlockPosition* pos);

  void ReduceLoad(BlockPosition* pos, MaskingReductionState* state);
  void ReduceStart(BlockPosition* pos, MaskingReductionState* state);

  void InsertNode(BlockPosition* pos, Node* node);

  JSGraph* js_graph_;
  Schedule* schedule_;
  Zone* temp_zone_;
  //  SourcePositionTable* source_positions_;
  Node* replacement_placeholder_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BRANCH_LOAD_MASKING_H_
