// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_ABSTRACT_ANALYSIS_H_
#define V8_COMPILER_TURBOSHAFT_ABSTRACT_ANALYSIS_H_

#include <cstdint>

#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/sidetable.h"

#if 0
#define TRACE_AA(...)         \
  do {                        \
    std::cout << __VA_ARGS__; \
  } while (false)
#else
#define TRACE_AA(...) \
  do {                \
  } while (false)
#endif

namespace v8::internal::compiler::turboshaft {

template <typename Domain, typename Derived>
class AbstractAnalysis {
 public:
  using domain_type = Domain;
  using derived_type = Derived;
  using table_type = SnapshotTable<domain_type, OpIndex>;

  AbstractAnalysis(const Graph& input_graph, Zone* zone)
      : input_graph_(input_graph),
        zone_(zone),
        table_(zone->New<table_type>(zone)),
        input_snapshots_(input_graph.op_id_count(), zone, &input_graph),
        opindex_to_key_map_(input_graph.op_id_count(), zone, &input_graph),
        block_exit_snapshots_(
            input_graph.block_count(),
            ZoneMap<const Block*, typename table_type::Snapshot>(zone), zone),
        predecessors_(zone) {}

  void Run() {
    for (uint32_t unprocessed_block_index = 0;
         unprocessed_block_index < input_graph_.block_count();) {
      auto block_index = BlockIndex{unprocessed_block_index};
      ++unprocessed_block_index;
      const Block& block = input_graph_.Get(block_index);

      TRACE_AA("AbstractAnalysis: " << block.index() << std::endl);

      ProcessBlock(block, &unprocessed_block_index);
    }
  }

  void ProcessBlock(const Block& block, uint32_t* unprocessed_block_index,
                    bool revisit_loop_header = false) {
    DCHECK_IMPLIES(revisit_loop_header, block.IsLoop());

    auto MergeInputSnapshots =
        [&](table_type::Key key,
            base::Vector<const domain_type> predecessors) -> domain_type {
      DCHECK_GT(predecessors.size(), 0);
      if (predecessors.size() == 1) return predecessors[0];
      domain_type result = predecessors[0];
      for (size_t i = 1; i < predecessors.size(); ++i) {
        result = domain_type::LeastUpperBound(result, predecessors[i], zone_);
      }
      return result;
    };

    auto op_range = input_graph_.OperationIndices(block);
    predecessors_.clear();
    if (!block.HasPredecessors()) {
      // This is the entry block.
      // DCHECK_EQ(*op_range.begin(), OpIndex::FromOffset(0));
      table_->StartNewSnapshot({}, MergeInputSnapshots);
      input_snapshots_[*op_range.begin()] = table_->Seal();
    } else {
      for (const Block* pred : block.PredecessorsIterable()) {
        auto& pred_exit_snapshots = block_exit_snapshots_[pred->index()];
        auto incoming_it = pred_exit_snapshots.find(&block);
        if (incoming_it == pred_exit_snapshots.end()) {
          // The only case where we might not have a snapshot for the
          // predecessor is when we visit a loop header for the first time.
          DCHECK(block.IsLoop() && pred == block.LastPredecessor());
        } else {
          predecessors_.push_back(incoming_it->second);
        }
      }
      std::reverse(predecessors_.begin(), predecessors_.end());
      table_->StartNewSnapshot(base::VectorOf(predecessors_),
                               MergeInputSnapshots);
      input_snapshots_[*op_range.begin()] = table_->Seal();
    }

    bool loop_needs_revisit = false;
    auto op_it = op_range.begin();
    DCHECK(input_snapshots_[*op_it].has_value());
    typename table_type::Snapshot input_snapshot =
        input_snapshots_[*op_it].value();
    for (; op_it != op_range.end();) {
      OpIndex index = *op_it;
      assert(table_->IsSealed());
      table_->StartNewSnapshot(base::VectorOf({input_snapshot}));

      const Operation& op = input_graph_.Get(index);
      derived_this()->ProcessOperation(index, op);

      ++op_it;
      if (op_it == op_range.end()) {
        assert(IsBlockTerminator(op.opcode));
        if (revisit_loop_header && loop_needs_revisit) {
          *unprocessed_block_index = block.index().id() + 1;
        }
        switch (op.opcode) {
          case Opcode::kGoto: {
            // We store the outgoing snapshot.
            // FIXME: Check for revisit.
            const Block* dest = op.Cast<GotoOp>().destination;
            block_exit_snapshots_[block.index()].insert_or_assign(
                dest, table_->Seal());
            // Check if we are on a back edge and must revisit the loop header.
            if (dest->IsLoop() && dest->index() <= block.index()) {
              DCHECK_EQ(dest->LastPredecessor(), &block);
              if (revisit_loop_header) {
                if (loop_needs_revisit) {
                  DCHECK(block.IsLoop());
                  // We have a single block loop. We queue revisiting of this
                  // block.
                  *unprocessed_block_index = block.index().id();
                }
              } else {
                // Reprocess the loop header. This will reset the
                // `unprocessed_block_index` to the block after the loop header
                // if this needs revisit.
                ProcessBlock(*dest, unprocessed_block_index, true);
              }
            }
            break;
          }
          case Opcode::kBranch: {
            const BranchOp& branch = op.template Cast<BranchOp>();
            auto common_snapshot = table_->Seal();
            // Refine true branch.
            table_->StartNewSnapshot(common_snapshot);
            derived_this()->RefineBranch(index, branch, true);
            block_exit_snapshots_[block.index()].insert_or_assign(
                branch.if_true, table_->Seal());
            // Refine false branch.
            table_->StartNewSnapshot(common_snapshot);
            derived_this()->RefineBranch(index, branch, false);
            block_exit_snapshots_[block.index()].insert_or_assign(
                branch.if_false, table_->Seal());
            break;
          }
          case Opcode::kCheckException: {
            const CheckExceptionOp& check_exception =
                op.template Cast<CheckExceptionOp>();
            auto snapshot = table_->Seal();
            block_exit_snapshots_[block.index()].insert_or_assign(
                check_exception.didnt_throw_block, snapshot);
            block_exit_snapshots_[block.index()].insert_or_assign(
                check_exception.catch_block, snapshot);
            break;
          }
          case Opcode::kSwitch: {
            const SwitchOp& swtch = op.template Cast<SwitchOp>();
            auto snapshot = table_->Seal();
            if (swtch.default_case) {
              block_exit_snapshots_[block.index()].insert_or_assign(
                  swtch.default_case, snapshot);
            }
            for (const SwitchOp::Case& cs : swtch.cases) {
              block_exit_snapshots_[block.index()].insert_or_assign(
                  cs.destination, snapshot);
            }
            break;
          }
          case Opcode::kReturn:
          case Opcode::kTailCall:
          case Opcode::kUnreachable:
          case Opcode::kDeoptimize:
            // We don't care.
            table_->Seal();
            break;
          default:
            UNREACHABLE();
        }
      } else if (revisit_loop_header && op.opcode == Opcode::kPhi) {
        // This is a loop phi. We want to widen state to terminate quickly.
        const auto& previous_snapshot = input_snapshots_[*op_it];
        DCHECK(previous_snapshot.has_value());
        auto current_snapshot = table_->Seal();
        table_->StartNewSnapshot(
            {previous_snapshot.value(), current_snapshot},
            [&](table_type::Key key,
                base::Vector<const domain_type> predecessors) -> domain_type {
              domain_type old_value = predecessors[0];
              domain_type new_value = predecessors[1];

              domain_type result = new_value;
              if (key.data() == index) {
                result = derived_this()->Widen(old_value, new_value);
                TRACE_AA("Widening: " << key.data() << ": " << old_value
                                      << " + " << new_value << " ~~> " << result
                                      << std::endl);
                DCHECK(derived_this()->LessThanOrEqual(new_value, result));
                loop_needs_revisit =
                    loop_needs_revisit ||
                    !derived_this()->LessThanOrEqual(result, old_value);
                return result;
              } else {
                // TRACE_AA("Replacing: " << key.data() << ": " << old_value
                //                        << " ~~> " << new_value << std::endl);
                // DCHECK(derived_this()->LessThanOrEqual(old_value,
                // new_value));
                return result;
              }
            });
        input_snapshot = table_->Seal();
        input_snapshots_[*op_it] = input_snapshot;
      } else {
        input_snapshot = table_->Seal();
        input_snapshots_[*op_it] = input_snapshot;
      }
    }
  }

  void Set(OpIndex index, const domain_type& value) {
    auto key = opindex_to_key_map_[index];
    if (!key.valid()) {
      key = table_->NewKey(index);
      opindex_to_key_map_[index] = key;
    }
    TRACE_AA("Setting " << index.id() << ": " << value << std::endl);
    table_->Set(key, value);
  }

  domain_type Get(OpIndex index,
                  const domain_type& default_value = domain_type{}) {
    auto key = opindex_to_key_map_[index];
    if (!key.valid()) return default_value;
    return table_->Get(key);
  }

 protected:
  derived_type* derived_this() { return static_cast<derived_type*>(this); }
  const derived_type* derived_this() const {
    return static_cast<const derived_type*>(this);
  }

  const Graph& input_graph_;
  Zone* zone_;
  table_type* table_;
  FixedOpIndexSidetable<typename table_type::MaybeSnapshot> input_snapshots_;
  FixedOpIndexSidetable<typename table_type::Key> opindex_to_key_map_;
  FixedBlockSidetable<ZoneMap<const Block*, typename table_type::Snapshot>>
      block_exit_snapshots_;
  const Block* current_block_ = nullptr;
  ZoneVector<typename table_type::Snapshot> predecessors_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ABSTRACT_ANALYSIS_H_
