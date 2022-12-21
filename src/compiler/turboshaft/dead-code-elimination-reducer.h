// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_DEAD_CODE_ELIMINATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_DEAD_CODE_ELIMINATION_REDUCER_H_

#include <iomanip>

#include "src/common/globals.h"
#include "src/compiler/backend/instruction-codes.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

struct ControlState {
  // Lattice:
  //
  //   None
  //  /  |  \
  // B1 ... Bn
  //  \  |  /
  //    Any
  //
  // We use ControlState to propagate information during the analysis about how
  // branches can be rewritten. Read the values like this:
  // - None: We cannot rewrite a branch, because we need the control flow (e.g.
  // because we have seen live operations on either branch or need the phi at
  // the merge).
  // - Bj: Control can be rewritten to go directly to Block Bj, because all
  // paths to that block are free of live operations.
  // - Any: This is the bottom element and it represents that we haven't seen
  // anything live yet and are free to rewrite branches to any block reachable
  // from the current block.
  enum Kind {
    kAny,
    kBlock,
    kNone,
  };

  static ControlState None() { return ControlState{kNone}; }
  static ControlState Block(BlockIndex block) {
    return ControlState{kBlock, block};
  }
  static ControlState Any() { return ControlState{kAny}; }

  explicit ControlState(Kind kind, BlockIndex block = BlockIndex::Invalid())
      : kind(kind), block(block) {}

  static ControlState LeastUpperBound(const ControlState& lhs,
                                      const ControlState& rhs) {
    switch (lhs.kind) {
      case Kind::kAny:
        return rhs;
      case Kind::kBlock: {
        if (rhs.kind == Kind::kAny) return lhs;
        if (rhs.kind == Kind::kNone) return rhs;
        if (lhs.block == rhs.block) return lhs;
        return None();
      }
      case Kind::kNone:
        return lhs;
    }
  }

  Kind kind;
  BlockIndex block;
};

inline std::ostream& operator<<(std::ostream& stream,
                                const ControlState& state) {
  switch (state.kind) {
    case ControlState::kNone:
      return stream << "None";
    case ControlState::kBlock:
      return stream << "Block(" << state.block << ")";
    case ControlState::kAny:
      return stream << "Any";
  }
}

inline bool operator==(const ControlState& lhs, const ControlState& rhs) {
  if (lhs.kind != rhs.kind) return false;
  if (lhs.kind == ControlState::kBlock) {
    DCHECK_EQ(rhs.kind, ControlState::kBlock);
    return lhs.block == rhs.block;
  }
  return true;
}

inline bool operator!=(const ControlState& lhs, const ControlState& rhs) {
  return !(lhs == rhs);
}

struct OperationState {
  // Lattice:
  //
  //   Live
  //    |
  // WeakLive
  //    |
  //   Dead
  //
  // Describes the liveness state of an operation. We use the notion of weak
  // liveness to express that an operation needs to be kept if we cannot
  // eliminate (jump over) the entire basic block. In other words: A weak live
  // operation will not be eliminated, but it doesn't prevent the propagation of
  // the control state to allow to jump over the block if it contains no
  // (strong) live operations. This will be useful to eliminate loops that are
  // kept alive only by the contained stack checks.
  enum Liveness : uint8_t {
    kDead,
    kWeakLive,
    kLive,
  };

  static Liveness LeastUpperBound(Liveness lhs, Liveness rhs) {
    static_assert(kLive > kWeakLive && kWeakLive > kDead);
    return std::max(lhs, rhs);
  }
};

inline std::ostream& operator<<(std::ostream& stream,
                                OperationState::Liveness liveness) {
  switch (liveness) {
    case OperationState::kDead:
      return stream << "Dead";
    case OperationState::kWeakLive:
      return stream << "WeakLive";
    case OperationState::kLive:
      return stream << "Live";
  }
  UNREACHABLE();
}

class DeadCodeAnalysis {
 public:
  explicit DeadCodeAnalysis(Graph& graph, Zone* phase_zone)
      : graph_(graph),
        liveness_(graph.op_id_count(), OperationState::kDead, phase_zone),
        entry_control_state_(graph.block_count(), ControlState::Any()),
        rewritable_branch_targets_(phase_zone) {}

  template <bool trace_analysis>
  void Run(ZoneVector<OperationState::Liveness>& liveness,
           ZoneMap<uint32_t, BlockIndex>& branch_rewrite_targets) {
    if constexpr (trace_analysis) {
      std::cout << "===== Running Dead Code Analysis =====\n";
    }
    for (uint32_t unprocessed_count = graph_.block_count();
         unprocessed_count > 0;) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_count - 1);
      --unprocessed_count;

      const Block& block = graph_.Get(block_index);
      if (V8_UNLIKELY(block.IsLoop())) {
        ProcessBlock<trace_analysis, true>(block, &unprocessed_count);
      } else {
        ProcessBlock<trace_analysis, false>(block, &unprocessed_count);
      }
    }

    if constexpr (trace_analysis) {
      std::cout << "===== Results =====\n== Operation State ==\n";
      for (Block b : graph_.blocks()) {
        std::cout << PrintAsBlockHeader{b} << ":\n";
        for (OpIndex index : graph_.OperationIndices(b)) {
          std::cout << " " << std::setw(8) << liveness_[index.id()] << " "
                    << std::setw(3) << index.id() << ": " << graph_.Get(index)
                    << "\n";
        }
      }

      std::cout << "== Rewritable Branches ==\n";
      for (auto [branch_id, target] : rewritable_branch_targets_) {
        DCHECK(target.valid());
        std::cout << " " << std::setw(3) << branch_id << ": Branch ==> Goto "
                  << target.id() << "\n";
      }
      std::cout << "==========\n";
    }

    liveness = std::move(liveness_);
    branch_rewrite_targets = std::move(rewritable_branch_targets_);
  }

  template <bool trace_analysis, bool is_loop>
  void ProcessBlock(const Block& block, uint32_t* unprocessed_count) {
    if constexpr (trace_analysis) {
      std::cout << "\n==========\n=== Processing " << PrintAsBlockHeader{block}
                << ":\n==========\nEXIT CONTROL STATE\n";
    }
    auto successors = SuccessorBlocks(block.LastOperation(graph_));
    ControlState control_state = ControlState::Any();
    for (size_t i = 0; i < successors.size(); ++i) {
      const auto& r = entry_control_state_[successors[i]->index().id()];
      if constexpr (trace_analysis) {
        std::cout << " Successor " << successors[i]->index() << ": " << r
                  << "\n";
      }
      control_state = ControlState::LeastUpperBound(control_state, r);
    }
    if constexpr (trace_analysis)
      std::cout << "Combined: " << control_state << "\n";

    // If control_state == ControlState::Block(b), then the merge block b is
    // reachable through every path starting at the current block without any
    // live operations.

    if constexpr (trace_analysis) std::cout << "OPERATION STATE\n";
    auto op_range = graph_.OperationIndices(block);
    bool has_live_phis = false;
    for (auto it = op_range.end(); it != op_range.begin();) {
      --it;
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);
      if constexpr (trace_analysis) std::cout << index << ":" << op << "\n";
      OperationState::Liveness op_state = liveness_[index.id()];

      if (op.Is<BranchOp>()) {
        if (control_state.kind != ControlState::kNone) {
          // Branch is still dead.
          op_state = OperationState::kWeakLive;
          // If we know a target block we can rewrite into a goto.
          if (control_state.kind == ControlState::kBlock) {
            BlockIndex target = control_state.block;
            DCHECK(target.valid());
            rewritable_branch_targets_[index.id()] = target;
          }
        } else {
          // Branch is live. We cannot rewrite it.
          op_state = OperationState::kLive;
          auto it = rewritable_branch_targets_.find(index.id());
          if (it != rewritable_branch_targets_.end()) {
            rewritable_branch_targets_.erase(it);
          }
        }
      } else if (op.Is<GotoOp>()) {
        // Gotos are WeakLive.
        op_state = OperationState::kWeakLive;
      } else if (op.Properties().is_required_when_unused) {
        op_state = OperationState::kLive;
      }

      if (op.Is<PhiOp>()) {
        has_live_phis = has_live_phis || (op_state == OperationState::kLive);

        if constexpr (is_loop) {
          const PhiOp& phi = op.Cast<PhiOp>();
          // Mark the loop backedge as used. Trigger a revisit if it wasn't
          // marked as used already.
          if (liveness_[phi.inputs()[PhiOp::kLoopPhiBackEdgeIndex].id()] <
              op_state) {
            if constexpr (trace_analysis) {
              std::cout
                  << "Operation state has changed. Need to revisit loop.\n";
            }
            Block* backedge = block.LastPredecessor();
            // Revisit the loop by increasing the {unprocessed_count} to include
            // all blocks of the loop.
            *unprocessed_count =
                std::max(*unprocessed_count, backedge->index().id() + 1);
          }
        }
      }

      // TODO(nicohartmann@): Handle Stack Guards to allow elimination of
      // otherwise empty loops. if(const CallOp* call = op.TryCast<CallOp>()) {
      //   if(std::string(call->descriptor->descriptor->debug_name())
      //     == "StackGuard") {
      //       DCHECK_EQ(op_state, OperationState::kLive);
      //       op_state = OperationState::kWeakLive;
      //     }
      // }

      DCHECK_LE(liveness_[index.id()], op_state);
      // If everything is still dead. We don't need to update anything.
      if (op_state == OperationState::kDead) continue;

      // We have a (weak) live operation.
      if constexpr (trace_analysis) {
        std::cout << " " << op_state << " <== " << liveness_[index.id()]
                  << "\n";
      }
      liveness_[index.id()] = op_state;

      if constexpr (trace_analysis) {
        if (op.input_count > 0) std::cout << " Updating inputs:\n";
      }
      for (OpIndex input : op.inputs()) {
        auto old_input_state = liveness_[input.id()];
        auto new_input_state =
            OperationState::LeastUpperBound(old_input_state, op_state);
        DCHECK_GE(new_input_state, old_input_state);
        if constexpr (trace_analysis) {
          std::cout << "  " << input << ": " << new_input_state
                    << " <== " << old_input_state << " || " << op_state << "\n";
        }
        liveness_[input.id()] = new_input_state;
      }

      if (op_state == OperationState::kLive &&
          control_state.kind != ControlState::kNone) {
        if constexpr (trace_analysis) {
          std::cout << "Block has live operations. New control state: "
                    << ControlState::None() << "\n";
        }
        control_state = ControlState::None();
      }
    }

    if constexpr (trace_analysis) {
      std::cout << "ENTRY CONTROL STATE\nAfter operations: " << control_state
                << "\n";
    }

    // If this block is a merge and we don't have any live phis, it is a
    // potential target for branch redirection.
    if (block.IsLoopOrMerge()) {
      if (!has_live_phis) {
        if (control_state.kind != ControlState::kBlock) {
          control_state = ControlState::Block(block.index());
          if constexpr (trace_analysis) {
            std::cout
                << "Block is loop or merge and has no live phi operations.\n";
          }
        } else if constexpr (trace_analysis) {
          std::cout << "Block is loop or merge and has no live phi "
                       "operations.\nControl state already has a goto block: "
                    << control_state << "\n";
        }
      }
      if (block.IsLoop() &&
          entry_control_state_[block.index().id()] != control_state) {
        if constexpr (trace_analysis) {
          std::cout << "Control state has changed. Need to revisit loop.\n";
        }
        Block* backedge = block.LastPredecessor();
        DCHECK_NOT_NULL(backedge);
        // Revisit the loop by increasing the {unprocessed_count} to include
        // all blocks of the loop.
        *unprocessed_count =
            std::max(*unprocessed_count, backedge->index().id() + 1);
      }
    }

    if constexpr (trace_analysis) {
      std::cout << "Final: " << control_state << "\n";
    }
    entry_control_state_[block.index().id()] = control_state;
  }

#if 0
  base::SmallVector<BlockIndex, 2> GetBlockSuccessors(const Block& block) {
    base::SmallVector<BlockIndex, 2> result;
    const Operation& last_op = block.LastOperation(graph_);
    if (const GotoOp* gto = last_op.TryCast<GotoOp>()) {
      result.push_back(gto->destination->index());
    } else if (const BranchOp* branch = last_op.TryCast<BranchOp>()) {
      result.push_back(branch->if_true->index());
      result.push_back(branch->if_false->index());
    } else if (last_op.Is<DeoptimizeOp>()) {
    } else if (const CallAndCatchExceptionOp* call =
                   last_op.TryCast<CallAndCatchExceptionOp>()) {
      result.push_back(call->if_success->index());
      result.push_back(call->if_exception->index());
    } else if (last_op.Is<TailCallOp>()) {
    } else if (last_op.Is<UnreachableOp>()) {
    } else if (last_op.Is<ReturnOp>()) {
    } else if (const SwitchOp* swtch = last_op.TryCast<SwitchOp>()) {
      for (const auto& c : swtch->cases) {
        result.push_back(c.destination->index());
      }
      result.push_back(swtch->default_case->index());
    } else {
      UNREACHABLE();
    }
    return result;
  }
#endif

 private:
  Graph& graph_;
  ZoneVector<OperationState::Liveness> liveness_;
  std::vector<ControlState> entry_control_state_;
  ZoneMap<uint32_t, BlockIndex> rewritable_branch_targets_;
};

template <class Next>
class DeadCodeEliminationReducer : public Next {
 public:
  using Next::Asm;

  template <class... Args>
  explicit DeadCodeEliminationReducer(const std::tuple<Args...>& args)
      : Next(args),
        liveness_(Asm().phase_zone()),
        branch_rewrite_targets_(Asm().phase_zone()),
        analyzer_(Asm().modifiable_input_graph(), Asm().phase_zone()) {}

  void Analyze() {
    // TODO(nicohartmann@): We might want to make this a flag.
    constexpr bool trace_analysis = false;
    analyzer_.Run<trace_analysis>(liveness_, branch_rewrite_targets_);
    Next::Analyze();
  }

  bool ShouldEliminateOperation(OpIndex index, const Operation& op) {
    DCHECK(!op.Is<BranchOp>());
    DCHECK(index.id() < liveness_.size());
    return liveness_[index.id()] == OperationState::kDead;
  }

  bool ShouldEliminateBranch(OpIndex index, const BranchOp& op,
                             BlockIndex& goto_target) {
    auto it = branch_rewrite_targets_.find(index.id());
    if (it == branch_rewrite_targets_.end()) return false;
    goto_target = it->second;
    return true;
  }

 private:
  ZoneVector<OperationState::Liveness> liveness_;
  ZoneMap<uint32_t, BlockIndex> branch_rewrite_targets_;
  DeadCodeAnalysis analyzer_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_DEAD_CODE_ELIMINATION_REDUCER_H_
