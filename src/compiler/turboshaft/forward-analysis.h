// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_FORWARD_ANALYSIS_H_
#define V8_COMPILER_TURBOSHAFT_FORWARD_ANALYSIS_H_

#include "src/base/container-utils.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/snapshot-table-opindex.h"
#include "src/compiler/turboshaft/utils.h"

namespace v8::internal::compiler::turboshaft {

template <typename Table, typename Derived>
class ForwardAnalysis {
 protected:
  using table_t = Table;

  ForwardAnalysis(const Graph& graph, Zone* zone)
      : graph_(graph),
        table_(zone, &graph),
        block_snapshots_(graph.block_count(), zone),
        predecessors_(zone) {}

 public:
  void Run() {
    for (uint32_t unprocessed_index = 0;
         unprocessed_index < graph_.block_count();) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_index);
      ++unprocessed_index;
      const Block& block = graph_.Get(block_index);

      analysis()->ProcessBlock(block, &unprocessed_index, false);
    }
  }

  void PrintState(std::ostream& stream) const {
    // TODO(nicohartmann@): Provide in a more generic way.
    UNIMPLEMENTED();
#if 0
    DCHECK(!table_.IsSealed());
    for(OpIndex index : graph_.AllOperationIndices()) {
      const compiler::Type& type = table_.Get(index);
      stream << "[" << index << "]: ";
      if(type.IsInvalid()) {
        stream << "INVALID\n";
      } else {
        stream << type << "\n";
      }
    }
#endif
  }

 protected:
  void ProcessBlock(const Block& block, uint32_t* unprocessed_index,
                    bool revisit_loop_header) {
    // Seal the current block first.
    DCHECK_EQ(table_.IsSealed(), current_block_ == nullptr);
    if (!table_.IsSealed()) {
      // If we process a new block while the previous one is still unsealed, we
      // finalize it.
      block_snapshots_[current_block_->index()].Set(table_.Seal());
      current_block_ = nullptr;
    }

    // Collect the snapshots of all predecessors.
    predecessors_.clear();
    for (const Block* pred : block.PredecessorsIterable()) {
      auto snapshot = block_snapshots_[pred->index()];
      if (V8_LIKELY(snapshot.has_value())) {
        predecessors_.push_back(snapshot.value());
      } else {
        // The only case where we might not have a snapshot for the
        // predecessor is when we visit a loop header for the first time.
        DCHECK(block.IsLoop() && pred == block.LastPredecessor() &&
               !revisit_loop_header);
      }
    }
    base::reverse(predecessors_);

    // Start a new snapshot for this block by merging information from
    // predecessors.
    auto CallMergeState =
        [a = analysis()](
            table_t::Key key,
            base::Vector<const typename table_t::Value> predecessors) ->
        typename table_t::Value { return a->MergeState(key, predecessors); };
    table_.StartNewSnapshot(base::VectorOf(predecessors_), CallMergeState);
    const auto remembered_entry_state = table_.RememberState();
    current_block_ = &block;

    // TODO(nicohartmann@): Might call into the analysis here again.

    auto op_range = graph_.OperationIndices(block);
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      const Operation& operation = graph_.Get(index);
      analysis()->ProcessOperation(table_, index, operation);

      if (const GotoOp* gto = operation.TryCast<GotoOp>()) {
        // Check if this is a backedge.
        if (gto->is_backedge) {
          DCHECK(gto->destination->IsLoop());
          DCHECK(gto->destination->index() <= current_block_->index());
          if (gto->destination->index() < current_block_->index()) {
            analysis()->ProcessBlock(*gto->destination, unprocessed_index,
                                     true);
          } else {
            // This is a single block loop. We must only revisit the current
            // header block if we actually need to, in order to prevent infinite
            // recursion.
            if (!revisit_loop_header ||
                table_.HasChangedSince(remembered_entry_state)) {
              // TODO(nicohartmann@): Could this potentially recurse infinitely?
              analysis()->ProcessBlock(*gto->destination, unprocessed_index,
                                       true);
            }
          }
        }
      }
    }

    if (V8_UNLIKELY(revisit_loop_header)) {
      DCHECK(block.IsLoop());
      predecessors_.clear();
      DCHECK(block_snapshots_[block.index()].has_value());
      predecessors_.push_back(block_snapshots_[block.index()].value());
      auto new_snapshot = table_.Seal();
      predecessors_.push_back(new_snapshot);

      auto CallWidenLoopState =
          [a = analysis()](
              table_t::Key key,
              base::Vector<const typename table_t::Value> predecessors) ->
          typename table_t::Value {
            DCHECK_EQ(predecessors.size(), 2);
            typename table_t::Value widened_value =
                a->WidenLoopState(key, predecessors[0], predecessors[1]);
            return widened_value;
          };
      table_.StartNewSnapshot(base::VectorOf(predecessors_),
                              CallWidenLoopState);
      if (table_.HasChangedSince(new_snapshot)) {
        // We need to revisit.
        *unprocessed_index = block.index().id() + 1;
      } else {
        // Drop this new state.
        table_.Seal();
      }
    }
  }

  table_t& table() { return table_; }

 private:
  Derived* analysis() { return static_cast<Derived*>(this); }

  const Graph& graph_;
  table_t table_;
  FixedBlockSidetable<typename table_t::MaybeSnapshot> block_snapshots_;
  const Block* current_block_ = nullptr;
  // {predecessors_} is used during merging, but we use an instance variable for
  // it, in order to save memory and not reallocate it for each merge.
  ZoneVector<typename table_t::Snapshot> predecessors_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_FORWARD_ANALYSIS_H_
