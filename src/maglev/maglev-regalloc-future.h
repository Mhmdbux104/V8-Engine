// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_REGALLOC_FUTURE_H_
#define V8_MAGLEV_MAGLEV_REGALLOC_FUTURE_H_

#include "src/codegen/reglist.h"
#include "src/compiler/backend/instruction.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"
#include "src/maglev/maglev-regalloc-data.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace maglev {

class ExperimentalRegisterAllocator {
 public:
  ExperimentalRegisterAllocator(MaglevCompilationInfo* compilation_info,
                                Graph* graph);
  void Apply();

  struct PendingRegister {
    explicit PendingRegister(ValueNode* value, int reg)
        : value(value), temp_reg(reg) {}

    ValueNode* value;
    int temp_reg;
  };

  compiler::AllocatedOperand ForceAllocate(Register reg, ValueNode* node,
                                           NodeBase* pos);
  void NodeInputPrepass(NodeBase* node, Input& input);
  void NodeInput(NodeBase* node, Input& input);
  Register GetNextRegister(NodeIdT id, std::list<Register> hint, NodeIdT pos);
  void AllocateNodeToReg(ValueNode* node, Register hint);
  void FixedSlotNode(ValueNode* node);
  void SpillNode(ValueNode* node);
  void AllocateNode(ValueNode* node, Register pending = no_reg);

  using PendingRegisters = std::map<NodeIdT, PendingRegister>;
  struct PendingGap {
    enum SourceKind { kFixed, kConstant } kind;
    union {
      compiler::AllocatedOperand source_operand;
      ValueNode* constant;
    };
    compiler::AllocatedOperand target;

    static PendingGap Fixed(compiler::AllocatedOperand source,
                            compiler::AllocatedOperand target) {
      PendingGap res(kFixed, target);
      res.source_operand = source;
      return res;
    }
    static PendingGap Constant(ValueNode* constant,
                               compiler::AllocatedOperand target) {
      PendingGap res(kConstant, target);
      res.constant = constant;
      return res;
    }

    void Print() {
      switch (kind) {
        case SourceKind::kFixed:
          std::cout << source_operand;
          break;
        case SourceKind::kConstant:
          std::cout << "v" << constant->id();
          break;
      }
      std::cout << "->" << target;
    }

   private:
    PendingGap(SourceKind kind, compiler::AllocatedOperand target)
        : kind(kind), target(target) {}
  };
  Node* PendingGapToGap(PendingGap gap, Node* node = nullptr);

  void SpillNow(Register reg, NodeIdT usage, NodeIdT at);
  void SpillNow(PendingRegisters::iterator pending, NodeIdT at);
  std::optional<PendingGap> SpillNow(PendingRegister& pending)
      __attribute__((warn_unused_result));
  void SpillAllPending(BasicBlock* block);
  void SpillAllPending(NodeIdT pos, bool need_restore);

  void Consts();
  void AllocateLazyDeopt(const LazyDeoptInfo& deopt_info);
  void AllocateEagerDeopt(Node* node);

  PendingRegisters::iterator UpdatePendingRegister(NodeBase* node, Input& input,
                                                   NodeIdT pos);

  void DumpState();

  void ClobberReg(Register reg, NodeIdT val);

  RegListBase<Register> blocked_;
  static constexpr NodeIdT kBlockedRegister = -1;
  std::vector<NodeIdT> pending_register_reservation_initial_state_;
  std::vector<NodeIdT> pending_register_reservation_;
  PendingRegisters pending_register_;

  int max_reg_num_ = 0;

  void ResolveGaps(BasicBlock* block, BasicBlock::Nodes::iterator& pos,
                   NodeBase* node);

  enum class GapPos { kBefore, kAfter };
  std::unordered_map<NodeIdT, std::vector<std::tuple<GapPos, PendingGap>>>
      pending_gaps_;

  std::unordered_set<NodeIdT> same_as_input_was_spilled_;

  void Verify();

 private:
  Graph* graph_;

  static constexpr uint32_t kStressModeBitsUsed = 3;
  uint32_t next_free_slot_ = 0;
  uint32_t next_free_untagged_slot_ = 0;
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_REGALLOC_FUTURE_H_
