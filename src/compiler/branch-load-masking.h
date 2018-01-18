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
class BlockEffectAndMask;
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
  struct MaskingReductionState {
    Node* effect = nullptr;
    Node* control = nullptr;
    Node* mask = nullptr;
  };

  class BlockEffectAndMask {
   public:
    Node* effect() const { return state_.effect; }
    void set_effect(Node* effect) { state_.effect = effect; }

    Node* mask() const { return state_.mask; }
    void set_mask(Node* mask) { state_.mask = mask; }

    void set_loop_phi_mask(Node* loop_phi_mask) {
      loop_phi_mask_ = loop_phi_mask;
    }
    Node* loop_phi_mask() const { return loop_phi_mask_; }

    void set_loop_effect_phi(Node* loop_effect_phi) {
      loop_effect_phi_ = loop_effect_phi;
    }
    Node* loop_effect_phi() const { return loop_effect_phi_; }

   private:
    MaskingReductionState state_;
    Node* loop_phi_mask_ = nullptr;    // Only used for loops.
    Node* loop_effect_phi_ = nullptr;  // Only used for loops.
  };

  Isolate* isolate() const;
  JSGraph* jsgraph() const { return js_graph_; }
  Graph* graph() const;
  Schedule* schedule() const { return schedule_; }
  Zone* temp_zone() const { return temp_zone_; }
  CommonOperatorBuilder* common() const;
  MachineOperatorBuilder* machine() const;

  void ProcessNode(BlockPosition* pos, MaskingReductionState* state);
  void ProcessControlNode(BlockPosition* pos, MaskingReductionState* state);

  void InsertMaskUpdateAtBlockStart(BlockPosition* pos,
                                    MaskingReductionState* state,
                                    NodeVector* inputs_buffer);
  void InsertMaskUpdateWithCondition(BlockPosition* pos,
                                     MaskingReductionState* state,
                                     Node* condition);
  void InsertMaskUpdateWithNegatedCondition(BlockPosition* pos,
                                            MaskingReductionState* state,
                                            Node* condition);

  void ReduceLoad(BlockPosition* pos, MaskingReductionState* state);
  void ReduceStart(BlockPosition* pos, MaskingReductionState* state);

  void CreateAndSetMaskPhi(BlockPosition* pos, MaskingReductionState* state,
                           NodeVector* inputs_buffer);
  void SetMaskPhiInputs(Node* mask_phi, BasicBlock* block);

  void SetEffectPhiInputs(Node* node, BasicBlock* block);
  void UpdateNodeWithState(Node* node, MaskingReductionState* state);

  void InsertNode(BlockPosition* pos, Node* node);
  void InsertMaskLoad(BlockPosition* pos, MaskingReductionState* state);
  void InsertMaskStore(BlockPosition* pos, MaskingReductionState* state);

  JSGraph* js_graph_;
  Schedule* schedule_;
  Zone* temp_zone_;
  Node* replacement_placeholder_;
  ZoneVector<BlockEffectAndMask> block_effect_mask_;
  Node* zero_offset_node_ = nullptr;
  Node* global_speculation_mask_address_node_ = nullptr;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BRANCH_LOAD_MASKING_H_
