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
  Register GetNextRegister(NodeIdT id, std::list<Register> hint);
  void AllocateNodeToReg(ValueNode* node, Register hint);
  void FixedSlotNode(ValueNode* node);
  void SpillNode(ValueNode* node);
  void AllocateNode(ValueNode* node, Register pending = no_reg);

  using PendingRegisters = std::map<NodeIdT, PendingRegister>;

  // TODO(olivf): This is now almost unused. Get rid of it.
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

  void UnspillHere(Register reg, NodeIdT usage);
  void UnspillHere(PendingRegisters::iterator pending);
  std::optional<PendingGap> GenerateUnspill(PendingRegister& pending)
      __attribute__((warn_unused_result));
  void SpillAllPending(BasicBlock* block);
  void SpillAllPendingExcept(NodeBase* node, bool need_restore);

  void Consts();
  void AllocateLazyDeopt(const LazyDeoptInfo& deopt_info);
  void AllocateEagerDeopt(Node* node);

  PendingRegisters::iterator UpdatePendingRegister(NodeBase* node,
                                                   Input& input);

  void DumpState(PendingRegisters* pending_register = nullptr);

  void ClobberReg(Register reg, NodeIdT val);

  RegListBase<Register> blocked_;
  static constexpr NodeIdT kBlockedRegister = -1;
  std::vector<NodeIdT> pending_register_reservation_initial_state_;

  std::vector<NodeIdT>* pending_register_reservation_;
  // TODO(olivf): Get rid of this.
  PendingRegisters* pending_register_;

  int max_reg_num_ = 0;

  void ResolveAllPendingGaps();

  struct PendingGaps {
    using PendingFixedGap =
        std::pair<compiler::AllocatedOperand, compiler::AllocatedOperand>;
    using PendingConstGap = std::pair<ValueNode*, compiler::AllocatedOperand>;
    // TODO(olivf): Find a less stupid way of storing this.
    struct PendingConstants {
      std::list<PendingConstGap> constant_gaps_;
      std::list<PendingFixedGap> fixed_unspill_gaps_;
      std::list<PendingFixedGap> fixed_input_gaps_;
      std::list<PendingFixedGap> fixed_gap_after_previous_;
    };

    struct ReverseNodeId {
      bool operator()(const NodeIdT a, const NodeIdT b) const { return b < a; }
    };
    using PendingGapsByNode =
        std::map<NodeIdT, PendingConstants, ReverseNodeId>;

    PendingGaps(size_t max_bb_id) : gaps_(max_bb_id), count_(max_bb_id) {}

    void AddMoveInputs(BasicBlock* block, NodeIdT pos, PendingGap gap) {
      DCHECK_NE(pos, kInvalidNodeId);
      switch (gap.kind) {
        case PendingGap::kFixed: {
          auto& gaps = gaps_[block->id()][pos].fixed_input_gaps_;
          if (gaps.size() == 0) {
            count_[block->id()]++;
          }
          gaps.push_back({gap.source_operand, gap.target});
          break;
        }
        case PendingGap::kConstant:
          gaps_[block->id()][pos].constant_gaps_.push_back(
              {gap.constant, gap.target});
          count_[block->id()]++;
      }
    }
    void AddUnspill(BasicBlock* block, NodeIdT pos, PendingGap gap) {
      DCHECK_NE(pos, kInvalidNodeId);
      switch (gap.kind) {
        case PendingGap::kFixed: {
          auto& gaps = gaps_[block->id()][pos].fixed_unspill_gaps_;
          if (gaps.size() == 0) {
            count_[block->id()]++;
          }
          gaps.push_back({gap.source_operand, gap.target});
          break;
        }
        case PendingGap::kConstant:
          gaps_[block->id()][pos].constant_gaps_.push_back(
              {gap.constant, gap.target});
          count_[block->id()]++;
      }
    }
    void AddMovePrevious(BasicBlock* block, NodeIdT pos, PendingGap gap) {
      DCHECK_NE(pos, kInvalidNodeId);
      switch (gap.kind) {
        case PendingGap::kFixed: {
          gaps_[block->id()][pos].fixed_gap_after_previous_.push_back(
              {gap.source_operand, gap.target});
          count_[block->id()]++;
          break;
        }
        case PendingGap::kConstant:
          UNREACHABLE();
      }
    }

    size_t num(BasicBlock* block) const { return count_[block->id()]; }
    const PendingGapsByNode& pending(BasicBlock* block) const {
      return gaps_[block->id()];
    }

   private:
    std::vector<PendingGapsByNode> gaps_;
    std::vector<size_t> count_;
  };

  void Verify();

 private:
  Graph* graph_;

  PendingGaps pending_gaps_;

  NodeIdT current_pos_ = kInvalidNodeId;
  NodeIdT next_pos_ = kInvalidNodeId;
  BasicBlock* current_block_ = nullptr;

  static constexpr uint32_t kStressModeBitsUsed = 3;
  uint32_t next_free_slot_ = 0;
  uint32_t next_free_untagged_slot_ = 0;
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_REGALLOC_FUTURE_H_
