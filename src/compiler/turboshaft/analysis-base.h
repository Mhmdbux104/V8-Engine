// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_ANALYSIS_BASE_H_
#define V8_COMPILER_TURBOSHAFT_ANALYSIS_BASE_H_

#include <compare>

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <typename State, typename Analysis>
class AnalysisBase {
 protected:
  using state_t = State;
  using analysis_t = Analysis;
  using table_t = SnapshotTable<state_t>;

  AnalysisBase(const Graph& graph, Zone* zone)
      : graph_(graph),
        table_(zone),
        op_to_key_mapping_(zone, &graph),
        block_to_snapshot_mapping_(graph.block_count(), zone),
        predecessors_(zone) {}

  void RunSinglePassAnalysis() {
    for (uint32_t unprocessed_index = 0;
         unprocessed_index < graph_.block_count(); ++unprocessed_index) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_index);
      const Block& block = graph_.Get(block_index);

      analysis()->ProcessBlock(block_index, block);
    }
  }

  void ProcessBlock(BlockIndex block_index, const Block& block,
                    bool revisit_loop_header = false) {
    // Seal the current block first.
    DCHECK(table_.IsSealed());
    DCHECK_NULL(current_block_);

    if (block.PredecessorCount() == 1) {
      const Block* pred = block.LastPredecessor();
      typename table_t::MaybeSnapshot pred_snapshot =
          block_to_snapshot_mapping_[pred->index()];
      DCHECK(pred_snapshot.has_value());
      table_.StartNewSnapshot(pred_snapshot.value());

      // We could be a target of a branch, if that's the case we might want to
      // refine the state on that.
      if (const BranchOp* branch =
              pred->LastOperation(graph()).template TryCast<BranchOp>()) {
        const bool is_true = branch->if_true == &block;
        analysis()->ProcessBranch(*branch, is_true);
      }
    } else {
      // Collect the snapshots of all predecessors.
      predecessors_.clear();
      for (const Block* pred : block.PredecessorsIterable()) {
        typename table_t::MaybeSnapshot pred_snapshot =
            block_to_snapshot_mapping_[pred->index()];
        if (pred_snapshot.has_value()) {
          predecessors_.push_back(pred_snapshot.value());
        } else {
          // The only case where we might not have a snapshot for the
          // predecessor is when we visit a loop header for the first time.
          DCHECK(block.IsLoop() && pred == block.LastPredecessor() &&
                 !revisit_loop_header);
        }
      }
      std::reverse(predecessors_.begin(), predecessors_.end());

      // Start a new snapshot for this block by merging information from
      // predecessors.
      {
        auto merge_fun =
            std::bind(&analysis_t::MergeState, analysis(),
                      std::placeholders::_1, std::placeholders::_2);
        table_.StartNewSnapshot(base::VectorOf(predecessors_), merge_fun);
      }
    }

    current_block_ = &block;

    if (trace_enabled_) {
      std::cout << "B" << block_index.id() << ":\n";
      for (auto key_it = op_to_key_mapping_.begin();
           key_it != op_to_key_mapping_.end(); ++key_it) {
        OpIndex index_with_state = key_it->first;
        std::cout << "      " << index_with_state << " -> "
                  << GetState(index_with_state) << "\n";
      }
    }

    // Process operations in this block.
    auto op_range = graph_.OperationIndices(block);
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);
      analysis()->ProcessOperation(index, op);

      if (trace_enabled_) {
        std::cout << std::setw(4) << std::right << index.id() << ": " << op
                  << "\n";
        for (auto key_it = op_to_key_mapping_.begin();
             key_it != op_to_key_mapping_.end(); ++key_it) {
          OpIndex index_with_state = key_it->first;
          std::cout << "      " << index_with_state << " -> "
                    << GetState(index_with_state) << "\n";
        }
      }
    }

    // Store block snapshot.
    DCHECK_NOT_NULL(current_block_);
    // TODO(nicohartmann): Combine with previous snapshot?
    block_to_snapshot_mapping_[current_block_->index()].Set(table_.Seal());
    current_block_ = nullptr;
  }

  const bool trace_enabled_ = true;

  state_t GetState(OpIndex index) {
    auto key = GetOrCreateKey(index);
    return table_.Get(key);
  }

  void SetState(OpIndex index, const state_t& state) {
    auto key = GetOrCreateKey(index);
    table_.Set(key, state);
  }

  table_t::Key GetOrCreateKey(OpIndex index) {
    const typename table_t::Key* pkey;
    if (op_to_key_mapping_.contains(index, &pkey)) return *pkey;
    typename table_t::Key key = table_.NewKey();
    op_to_key_mapping_[index] = key;
    return key;
  }

  analysis_t* analysis() { return static_cast<analysis_t*>(this); }
  const analysis_t* analysis() const {
    return static_cast<const analysis_t*>(this);
  }

  const Graph& graph() const { return graph_; }

 public:
 private:
  const Graph& graph_;
  table_t table_;
  SparseOpIndexSideTable<typename table_t::Key> op_to_key_mapping_;
  FixedBlockSidetable<typename table_t::MaybeSnapshot>
      block_to_snapshot_mapping_;
  ZoneVector<typename table_t::Snapshot> predecessors_;
  const Block* current_block_ = nullptr;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ANALYSIS_BASE_H_
