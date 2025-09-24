// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_ANALYZER_H_
#define V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_ANALYZER_H_

#include "src/base/logging.h"
#include "src/compiler/turboshaft/analyzer-iterator.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/loop-finder.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/snapshot-table-opindex.h"
#include "src/zone/zone-containers.h"

#define TRACE(...)                                                          \
  do {                                                                      \
    if (v8_flags.trace_wasm_bounds_checks_elimination) PrintF(__VA_ARGS__); \
  } while (false)

namespace v8::internal::compiler::turboshaft {

// Analyzer that performs fixed-point iteration to compute value ranges
// for bounds check elimination in WebAssembly Memory64 operations.
//
// NOTE: This analysis is specifically designed for TrapIf elimination and uses
// conservative approximations that preserve correctness for bounds checking.
// The analysis may not be suitable for other optimization purposes.
class V8_EXPORT_PRIVATE WasmBoundsCheckAnalyzer {
  // Range information for SSA values in 64-bit address space.
  struct ValueRange {
    uint64_t min;
    uint64_t max;

    ValueRange() : min(0), max(UINT64_MAX) {}
    ValueRange(uint64_t min_val, uint64_t max_val)
        : min(min_val), max(max_val) {}

    bool operator==(const ValueRange& other) const {
      return min == other.min && max == other.max;
    }

    bool operator!=(const ValueRange& other) const { return !(*this == other); }

    bool IsConstant() const { return min == max; }

    bool IsWithinBounds(uint64_t memory_size, uint64_t access_size) const {
      return max + access_size <= memory_size;
    }

    ValueRange Intersect(const ValueRange& other) const {
      return ValueRange(std::max(min, other.min), std::min(max, other.max));
    }

    ValueRange Union(const ValueRange& other) const {
      return ValueRange(std::min(min, other.min), std::max(max, other.max));
    }

    static ValueRange FromConstant(uint64_t value) {
      return ValueRange(value, value);
    }

    static ValueRange Unknown() { return ValueRange(0, UINT64_MAX); }
    inline bool IsUnknown() const { return min == 0 && max == UINT64_MAX; }

    // Convert signed range to unsigned interpretation
    static ValueRange FromSignedRange(int64_t signed_min, int64_t signed_max) {
      // Cast to unsigned - this preserves bit patterns
      uint64_t unsigned_min = static_cast<uint64_t>(signed_min);
      uint64_t unsigned_max = static_cast<uint64_t>(signed_max);

      if (signed_min >= 0 && signed_max >= 0) {
        // Both positive - direct conversion
        return ValueRange(unsigned_min, unsigned_max);
      } else if (signed_min < 0 && signed_max < 0) {
        // Both negative - they become large unsigned values
        return ValueRange(unsigned_min, unsigned_max);
      } else {
        // Range crosses zero - this becomes two ranges in unsigned space
        // For simplicity, return unknown range
        // (A more sophisticated implementation could handle this)
        return ValueRange::Unknown();
      }
    }

    // Check if this range represents non-negative values
    bool IsNonNegative() const {
      return max <= static_cast<uint64_t>(INT64_MAX);
    }
  };

  class RangeTable : public SparseOpIndexSnapshotTable<ValueRange> {
   public:
    explicit RangeTable(Zone* zone)
        : SparseOpIndexSnapshotTable<ValueRange>(zone) {}
  };

 public:
  WasmBoundsCheckAnalyzer(Zone* phase_zone, Graph* input_graph,
                          const wasm::FunctionSig* wasm_sig)
      : input_graph_(input_graph),
        loop_finder_(phase_zone, input_graph, LoopFinder::Config{}),
        range_table_(phase_zone),
        parameter_index_to_op_index_(phase_zone),
        parameter_ranges_(phase_zone),
        eliminable_bounds_checks_(phase_zone),
        block_snapshots_(phase_zone),
        iteration_global_ranges_(phase_zone),
        phase_zone_(phase_zone),
        wasm_sig_(wasm_sig) {
    CacheParameterRanges();
    RunAnalysis();
  }

  bool CanEliminateBoundsCheck(OpIndex trap_if_index) const {
    auto it = eliminable_bounds_checks_.find(trap_if_index);
    return it != eliminable_bounds_checks_.end() && it->second;
  }

 private:
  void SetRange(OpIndex index, const ValueRange& range) {
    // TRACE("Set range %d [%llx, %llx]\n", index.id(), range.min, range.max);
    range_table_.Set(index, range);

    // Also update global tracking
    UpdateIterationGlobalRange(index, range);
  }
  ValueRange GetRange(OpIndex index) const {
    ValueRange range = range_table_.Get(index);
    // TRACE("Get range %d -> [%llx, %llx]\n", index.id(), range.min,
    // range.max);
    return range;
  }

  void RunAnalysis();
  void BindBlock(const Block* block);
  void AnalyzeBlock(const Block* block);
  void ProcessOperation(OpIndex index, const Operation& op,
                        const Block* current_block);

  // Range analysis operations
  ValueRange AnalyzeParameter(const ParameterOp& op);
  ValueRange AnalyzeComparison(const ComparisonOp& op);
  ValueRange AnalyzeWordBinop(OpIndex index, const WordBinopOp& op);

  ValueRange AnalyzePhi(OpIndex index, const PhiOp& op,
                        const Block* current_block);
  ValueRange AnalyzeLoopBound(OpIndex induction_var, const Block* loop_header);
  const Block* FindLoopExitBlock(const Block* loop_header,
                                 const Block* exit_target);
  WasmBoundsCheckAnalyzer::ValueRange ExtractBoundFromExitCondition(
      OpIndex induction_var, const Block* exit_block);

  ValueRange AnalyzeChange(OpIndex index, const ChangeOp& op);
  ValueRange AnalyzeSelect(const SelectOp& op);
  void AnalyzeTrapIf(OpIndex index, const TrapIfOp& op);
  void AnalyzeBranch(const BranchOp& branch, const Block* current_block);

  void CreateBranchSnapshots(const ComparisonOp& comp, const Block* true_block,
                             const Block* false_block);
  void ApplyTrueBranchRefinement(const ComparisonOp& comp, OpIndex left_index,
                                 OpIndex right_index,
                                 const ValueRange& left_range,
                                 const ValueRange& right_range);
  void ApplyFalseBranchRefinement(const ComparisonOp& comp, OpIndex left_index,
                                  OpIndex right_index,
                                  const ValueRange& left_range,
                                  const ValueRange& right_range);

  // Fixed-point iteration methods
  void ExtractCurrentRanges(ZoneUnorderedMap<OpIndex, ValueRange>& ranges);
  void InitializeIterationWithGlobalRanges(
      const ZoneUnorderedMap<OpIndex, ValueRange>& global_ranges);
  void UpdateIterationGlobalRange(OpIndex index, const ValueRange& range);
  void UpdateGlobalRanges(
      ZoneUnorderedMap<OpIndex, ValueRange>& global_ranges,
      const ZoneUnorderedMap<OpIndex, ValueRange>& current_ranges);
  static bool HasIterationChanged(
      const ZoneUnorderedMap<OpIndex, ValueRange>& previous_ranges,
      const ZoneUnorderedMap<OpIndex, ValueRange>& current_ranges);
  void CacheParameterRanges();
  void RestoreParameterRanges();

  static constexpr int kMaxIterations = 20;

  Graph* input_graph_;
  LoopFinder loop_finder_;
  RangeTable range_table_;
  ZoneUnorderedMap<int, OpIndex> parameter_index_to_op_index_;
  ZoneUnorderedMap<int, ValueRange>
      parameter_ranges_;  // parameter_index -> range
  ZoneUnorderedMap<OpIndex, bool> eliminable_bounds_checks_;
  ZoneUnorderedMap<BlockIndex, typename RangeTable::Snapshot> block_snapshots_;
  // Track ranges across all contexts during analysis
  ZoneUnorderedMap<OpIndex, ValueRange> iteration_global_ranges_;
  Zone* phase_zone_;
  const wasm::FunctionSig* wasm_sig_;
};

}  // namespace v8::internal::compiler::turboshaft

#undef TRACE

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_ANALYZER_H_
