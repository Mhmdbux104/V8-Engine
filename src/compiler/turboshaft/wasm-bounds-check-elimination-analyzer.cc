// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/wasm-bounds-check-elimination-analyzer.h"

#include "src/compiler/turboshaft/operations.h"

#define TRACE(...)                                                          \
  do {                                                                      \
    if (v8_flags.trace_wasm_bounds_checks_elimination) PrintF(__VA_ARGS__); \
  } while (false)

namespace v8::internal::compiler::turboshaft {

void WasmBoundsCheckAnalyzer::RunAnalysis() {
  bool changed = true;
  int iteration = 0;

  // Global range map that persists across iterations.
  ZoneUnorderedMap<OpIndex, ValueRange> global_ranges(phase_zone_);

  while (changed && iteration < kMaxIterations) {
    iteration++;
    TRACE("=== Fixed-point iteration %d ===\n", iteration);

    // Clear state for this iteration.
    eliminable_bounds_checks_.clear();
    iteration_global_ranges_.clear();
    block_snapshots_.clear();

    // For iterations 2+: seal previous state and start fresh.
    if (iteration > 1) {
      range_table_.Seal();
    }

    // Now run the analysis using the snapshot table for control flow.
    AnalyzerIterator iterator(phase_zone_, *input_graph_, loop_finder_);
    while (iterator.HasNext()) {
      const Block* block = iterator.Next();
      BindBlock(block);  // Handle control flow with snapshot table.

      // Initialize with global ranges after block 0 creates its snapshot.
      if (block->index().id() == 0 && iteration > 1) {
        InitializeIterationWithGlobalRanges(global_ranges);
      }

      AnalyzeBlock(block);  // Analyze operations in block
    }

    // Extract all ranges computed in this iteration and update global_ranges.
    ZoneUnorderedMap<OpIndex, ValueRange> current_ranges(phase_zone_);
    ExtractCurrentRanges(current_ranges);

    // Check convergence against previous iteration.
    changed =
        (iteration == 1) || HasIterationChanged(global_ranges, current_ranges);

    // Update global ranges with the results from this iteration
    UpdateGlobalRanges(global_ranges, current_ranges);

    TRACE("Iteration %d: %s\n", iteration, changed ? "CHANGED" : "CONVERGED");
  }

  // Final seal after analysis is complete
  range_table_.Seal();

  TRACE("Analysis completed after %d iterations\n", iteration);
}

void WasmBoundsCheckAnalyzer::InitializeIterationWithGlobalRanges(
    const ZoneUnorderedMap<OpIndex, ValueRange>& global_ranges) {
  // Do not call StartNewSnapshot() here, the snapshot is already active from
  // BindBlock(). Just populate the active snapshot with ranges from previous
  // iterations.

  TRACE("Initializing iteration with %zu global ranges\n",
        global_ranges.size());

  for (const auto& [index, range] : global_ranges) {
    SetRange(index, range);
    TRACE("Global range: %d -> [%llx, %llx]\n", index.id(), range.min,
          range.max);
  }
}

void WasmBoundsCheckAnalyzer::UpdateGlobalRanges(
    ZoneUnorderedMap<OpIndex, ValueRange>& global_ranges,
    const ZoneUnorderedMap<OpIndex, ValueRange>& current_ranges) {
  // Update the global ranges with results from this iteration.
  // This is where fixed-point convergence happens.
  for (const auto& [index, current_range] : current_ranges) {
    auto it = global_ranges.find(index);
    if (it == global_ranges.end() || it->second != current_range) {
      global_ranges[index] = current_range;
      TRACE("Updated global range: %d -> [%llx, %llx]\n", index.id(),
            current_range.min, current_range.max);
    }
  }
}

bool WasmBoundsCheckAnalyzer::HasIterationChanged(
    const ZoneUnorderedMap<OpIndex, ValueRange>& global_ranges,
    const ZoneUnorderedMap<OpIndex, ValueRange>& current_ranges) {
  // Check if any range has changed from the global state.
  // TODO(paolosev@microsoft.com) this could be faster!
  for (const auto& [index, current_range] : current_ranges) {
    auto prev_it = global_ranges.find(index);
    if (prev_it == global_ranges.end()) {
      // New range that didn't exist before.
      TRACE("New range for %d: [%llx, %llx]\n", index.id(), current_range.min,
            current_range.max);
      return true;
    }

    if (prev_it->second != current_range) {
      TRACE("Range changed for %d: [%llx, %llx] -> [%llx, %llx]\n", index.id(),
            prev_it->second.min, prev_it->second.max, current_range.min,
            current_range.max);
      return true;
    }
  }

  // Check for ranges that disappeared.
  for (const auto& [index, global_range] : global_ranges) {
    if (current_ranges.find(index) == current_ranges.end()) {
      TRACE("Range disappeared for %d: [%llx, %llx]\n", index.id(),
            global_range.min, global_range.max);
      return true;
    }
  }

  return false;
}

void WasmBoundsCheckAnalyzer::UpdateIterationGlobalRange(
    OpIndex index, const ValueRange& range) {
  auto it = iteration_global_ranges_.find(index);
  if (it == iteration_global_ranges_.end()) {
    iteration_global_ranges_[index] = range;
    TRACE("Global range tracking: new %d -> [%llx, %llx]\n", index.id(),
          range.min, range.max);
  } else {
    // Union with existing range from other contexts within this iteration.
    ValueRange old_range = it->second;
    ValueRange new_range = old_range.Union(range);
    if (new_range != old_range) {
      iteration_global_ranges_[index] = new_range;
      TRACE(
          "Global range tracking: union %d -> [%llx, %llx] (was [%llx, "
          "%llx])\n",
          index.id(), new_range.min, new_range.max, old_range.min,
          old_range.max);
    }
  }
}

void WasmBoundsCheckAnalyzer::ExtractCurrentRanges(
    ZoneUnorderedMap<OpIndex, ValueRange>& ranges) {
  ranges = iteration_global_ranges_;
  TRACE("Extracted %zu ranges from iteration global tracking\n", ranges.size());
}

void WasmBoundsCheckAnalyzer::BindBlock(const Block* block) {
  BlockIndex block_id = block->index();

  if (block_id.id() == 0) {
    // First block - start initial snapshot.
    range_table_.StartNewSnapshot();
    return;
  }

  if (block->PredecessorCount() == 0) {
    // Unreachable block.
    auto snapshot = range_table_.Seal();
    block_snapshots_.emplace(block_id, snapshot);
    range_table_.StartNewSnapshot();
  } else if (block->PredecessorCount() == 1) {
    // Single predecessor: check if we have a pre-computed snapshot for this
    // block.
    auto it = block_snapshots_.find(block_id);
    if (it != block_snapshots_.end()) {
      // We have a pre-computed snapshot (e.g., from branch refinement).
      auto current_snapshot = range_table_.Seal();

      // Merge current snapshot (with parameter ranges and values computed so
      // far) with the pre-computed snapshot.
      range_table_.StartNewSnapshot(
          {current_snapshot, it->second},
          [](auto key, auto predecessor_values) {
            // Merge function: if branch snapshot has a value, use it; otherwise
            // use current.
            DCHECK_LE(predecessor_values.size(), 2);
            // Here predecessor_values[0] is the current snapshot we just
            // sealed, and predecessor_values[1] is the pre-computed snapshot
            // (if it exists).
            if (predecessor_values.size() == 2 &&
                predecessor_values[1] != ValueRange::Unknown()) {
              // Intersect branch-refined with current flow for best precision.
              return predecessor_values[0].Intersect(predecessor_values[1]);
            }
            return predecessor_values[0];  // Use current snapshot.
          });

      // After merge, manually restore parameter ranges to prevent corruption.
      RestoreParameterRanges();

      TRACE("BindBlock: Loading pre-computed snapshot for block %d\n",
            block_id.id());
    } else {
      // No pre-computed snapshot, continue with current snapshot.
      TRACE("BindBlock: Continuing with current snapshot for block %d\n",
            block_id.id());
    }
  } else {
    // Multiple predecessors - collect predecessor snapshots.
    base::SmallVector<typename RangeTable::Snapshot, 4> predecessor_snapshots;

    for (const Block* pred : block->Predecessors()) {
      auto it = block_snapshots_.find(pred->index());
      if (it != block_snapshots_.end()) {
        predecessor_snapshots.push_back(it->second);
      }
    }

    if (!predecessor_snapshots.empty()) {
      range_table_.Seal();

      // Do standard union merge of predecessors.
      range_table_.StartNewSnapshot(
          base::VectorOf(predecessor_snapshots),
          [](auto key, auto predecessor_values) {
            if (predecessor_values.empty()) return ValueRange::Unknown();
            ValueRange result = predecessor_values[0];
            for (size_t i = 1; i < predecessor_values.size(); ++i) {
              result = result.Union(predecessor_values[i]);
            }
            return result;
          });

      // Check for pre-computed snapshot for this block and intersect!
      auto precomputed_it = block_snapshots_.find(block_id);
      if (precomputed_it != block_snapshots_.end()) {
        // We have both predecessor union AND a pre-computed snapshot.
        auto union_snapshot = range_table_.Seal();

        range_table_.StartNewSnapshot(
            {union_snapshot, precomputed_it->second},
            [](auto key, auto predecessor_values) {
              if (predecessor_values.size() == 2 &&
                  predecessor_values[1] != ValueRange::Unknown()) {
                // Intersect union of predecessors with pre-computed constraints
                return predecessor_values[0].Intersect(predecessor_values[1]);
              }
              return predecessor_values[0];
            });

        TRACE(
            "BindBlock: Intersected predecessor union with pre-computed "
            "snapshot for block %d\n",
            block_id.id());
      }

      // After merge, manually restore parameter ranges to prevent corruption.
      RestoreParameterRanges();

      TRACE(
          "BindBlock: Merged %zu predecessor snapshots for block %d with "
          "parameter range restoration\n",
          predecessor_snapshots.size(), block_id.id());
    }
  }
}

void WasmBoundsCheckAnalyzer::CacheParameterRanges() {
  // Find and cache all parameter ranges during initialization
  for (const Block& block : input_graph_->blocks()) {
    for (const Operation& op : input_graph_->operations(block)) {
      if (op.opcode == Opcode::kParameter) {
        const ParameterOp& param = op.Cast<ParameterOp>();
        OpIndex op_index = input_graph_->Index(op);
        ValueRange range = AnalyzeParameter(param);

        parameter_ranges_[param.parameter_index] = range;
        parameter_index_to_op_index_[param.parameter_index] = op_index;

        TRACE("Cached parameter %d (OpIndex %d) range [%llx, %llx]\n",
              param.parameter_index, op_index.id(), range.min, range.max);
      }
    }
  }
}

void WasmBoundsCheckAnalyzer::RestoreParameterRanges() {
  // For all parameters, set their correct ranges.
  // This prevents parameter ranges from being corrupted by Union() operations.

  for (const auto& [param_index, range] : parameter_ranges_) {
    auto op_it = parameter_index_to_op_index_.find(param_index);
    if (op_it != parameter_index_to_op_index_.end()) {
      SetRange(op_it->second, range);

      TRACE("Restored parameter %d (OpIndex %d) range to [%llx, %llx]\n",
            param_index, op_it->second.id(), range.min, range.max);
    }
  }
}

void WasmBoundsCheckAnalyzer::AnalyzeBlock(const Block* block) {
  for (const Operation& op : input_graph_->operations(*block)) {
    OpIndex index = input_graph_->Index(op);
    ProcessOperation(index, op, block);
  }

  // Save snapshot for this block after processing all operations.
  auto snapshot = range_table_.Seal();
  block_snapshots_.emplace(block->index(), snapshot);
  range_table_.StartNewSnapshot();
}

void WasmBoundsCheckAnalyzer::ProcessOperation(OpIndex index,
                                               const Operation& op,
                                               const Block* current_block) {
  switch (op.opcode) {
    case Opcode::kConstant: {
      const ConstantOp& constant = op.Cast<ConstantOp>();
      if (constant.IsIntegral()) {
        TRACE("AnalyzeConstant %d integral %llx\n", index.id(),
              constant.integral());
        ValueRange new_range = ValueRange::FromConstant(constant.integral());
        SetRange(index, new_range);
      }
      break;
    }
    case Opcode::kComparison: {
      const ComparisonOp& comp = op.Cast<ComparisonOp>();
      ValueRange new_range = AnalyzeComparison(comp);
      TRACE("AnalyzeComparison %d\n", index.id());
      SetRange(index, new_range);
      break;
    }

    case Opcode::kWordBinop: {
      const WordBinopOp& binop = op.Cast<WordBinopOp>();
      ValueRange new_range = AnalyzeWordBinop(index, binop);
      SetRange(index, new_range);
      break;
    }

    case Opcode::kPhi: {
      ValueRange new_range = AnalyzePhi(index, op.Cast<PhiOp>(), current_block);
      TRACE("AnalyzePhi %d\n", index.id());
      SetRange(index, new_range);
      break;
    }

    case Opcode::kChange: {
      const ChangeOp& change = op.Cast<ChangeOp>();
      ValueRange new_range = AnalyzeChange(index, change);
      SetRange(index, new_range);
      break;
    }

    case Opcode::kSelect: {
      const SelectOp& select = op.Cast<SelectOp>();
      TRACE("AnalyzeSelect %d\n", index.id());
      ValueRange new_range = AnalyzeSelect(select);
      SetRange(index, new_range);
      break;
    }

    case Opcode::kTrapIf: {
      const TrapIfOp& trap = op.Cast<TrapIfOp>();
      TRACE("AnalyzeTrapIf %d\n", index.id());
      AnalyzeTrapIf(index, trap);
      // TrapIf doesn't produce a range, just marks for elimination.
      break;
    }

    case Opcode::kBranch: {
      const BranchOp& branch = op.Cast<BranchOp>();
      TRACE("AnalyzeBranch %d\n", index.id());
      AnalyzeBranch(branch, current_block);
      // Branch doesn't produce a range, but refines ranges for successors.
      break;
    }

    default:
      // Unknown operation, use default range
      break;
  }
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeParameter(
    const ParameterOp& param) {
  // - Param 0 is always the instance (wasm::kWasmInstanceDataParameterIndex).
  // - Function arguments start at index 1.
  // - We need the signature to determine actual parameter types

  if (param.parameter_index == 0) {
    // Instance parameter - not relevant for bounds checking.
    return ValueRange::Unknown();
  }

  if (!wasm_sig_) {
    // No signature available - be conservative
    return ValueRange::Unknown();
  }

  size_t wasm_param_index = param.parameter_index - 1;  // Skip instance data
  DCHECK_LT(wasm_param_index, wasm_sig_->parameter_count());
  wasm::ValueType wasm_param_type = wasm_sig_->GetParam(wasm_param_index);

  if (wasm_param_type == wasm::kWasmI32) {
    // i32 parameter: constrain to valid i32 range [0, UINT32_MAX]
    TRACE(
        "Parameter %d (wasm index %zu) is i32: constrained to [0, "
        "UINT32_MAX]\n",
        param.parameter_index, wasm_param_index);
    return ValueRange(0, UINT32_MAX);
  } else if (wasm_param_type == wasm::kWasmI64) {
    // i64 parameter - could be anything in 64-bit space.
    TRACE("Parameter %d (wasm index %zu) is i64: using unknown range\n",
          param.parameter_index, wasm_param_index);
    return ValueRange::Unknown();
  } else {
    // Other types (f32, f64, ref types, etc.) - not relevant for memory
    // addressing
    TRACE("Parameter %d (wasm index %zu) is %s: using unknown range\n",
          param.parameter_index, wasm_param_index,
          wasm_param_type.name().c_str());
    return ValueRange::Unknown();
  }
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeComparison(
    const ComparisonOp& comp) {
  return ValueRange(0, 1);  // Comparisons produce 0 or 1.
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeWordBinop(
    OpIndex index, const WordBinopOp& op) {
  ValueRange left_range = GetRange(op.left());
  ValueRange right_range = GetRange(op.right());

  // Check if operands came from i32 values by looking at their ranges.
  bool left_is_i32_derived = left_range.max <= UINT32_MAX;
  bool right_is_i32_derived = right_range.max <= UINT32_MAX;

  TRACE(
      "AnalyzeWordBinop %d left: %d -> [%llx, %llx]%s right: %d -> [%llx, "
      "%llx]\n",
      index.id(), op.left().id(), left_range.min, left_range.max,
      left_is_i32_derived ? " (i32)" : "", op.right().id(), right_range.min,
      right_range.max, right_is_i32_derived ? " (i32)" : "");

  switch (op.kind) {
    case WordBinopOp::Kind::kAdd:
      // If both operands are i32-derived, the result has tighter bounds.
      if (left_is_i32_derived && right_is_i32_derived) {
        // Maximum possible result is UINT32_MAX + UINT32_MAX
        uint64_t max_i32_sum = static_cast<uint64_t>(UINT32_MAX) + UINT32_MAX;
        uint64_t result_max = left_range.max + right_range.max;
        if (result_max <= max_i32_sum) {
          TRACE("i32 + i32 addition: result bounded by i32 constraints\n");
          return ValueRange(left_range.min + right_range.min, result_max);
        }
      }

      // Fall back to general case. Simple addition - watch for overflow.
      if (left_range.max + right_range.max < left_range.max) {
        return ValueRange::Unknown();  // Overflow
      }
      return ValueRange(left_range.min + right_range.min,
                        left_range.max + right_range.max);

    case WordBinopOp::Kind::kSub:
      // If both operands are i32-derived, the result has tighter bounds.
      if (left_is_i32_derived && right_is_i32_derived) {
        // Subtraction of i32 values is more predictable
        if (left_range.min >= right_range.max) {
          TRACE("i32 - i32 subtraction: no underflow possible\n");
          return ValueRange(left_range.min - right_range.max,
                            left_range.max - right_range.min);
        }
      }

      // Fall back to general case. Simple subtraction - watch for underflow.
      if (left_range.min < right_range.max) {
        return ValueRange::Unknown();  // Potential underflow
      }
      return ValueRange(left_range.min - right_range.max,
                        left_range.max - right_range.min);

    default:
      return ValueRange::Unknown();
  }
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzePhi(
    OpIndex index, const PhiOp& op, const Block* current_block) {
  DCHECK_GT(op.input_count, 0);

  // Snapshot table automatically provides correct ranges from predecessors
  ValueRange result = GetRange(op.input(0));
  TRACE("\tinput %d) %d  -> [%llx, %llx]\n", 0, op.input(0).id(), result.min,
        result.max);

  for (int i = 1; i < op.input_count; ++i) {
    ValueRange input_range = GetRange(op.input(i));
    result = result.Union(input_range);
    TRACE("\tinput %d) %d -> [%llx, %llx]\n", i, op.input(i).id(),
          input_range.min, input_range.max);
  }

  // Special handling for loop induction variables
  if (current_block->IsLoop() && op.input_count == 2) {
    // This might be an induction variable: phi(init, step)
    ValueRange init_range = GetRange(op.input(0));
    OpIndex step_index = op.input(1);
    const Operation& step_op = input_graph_->Get(step_index);

    if (auto binop = step_op.TryCast<WordBinopOp>()) {
      if (binop->kind == WordBinopOp::Kind::kAdd && binop->left() == index) {
        // Pattern: i = phi(init, i + step)
        ValueRange step_range = GetRange(binop->right());
        if (step_range.IsConstant() && step_range.min > 0) {
          // Try to find the actual loop bound by analyzing the exit condition
          ValueRange loop_bound = AnalyzeLoopBound(index, current_block);
          if (!loop_bound.IsUnknown()) {
            TRACE("Found loop bound: [%llx, %llx]\n", loop_bound.min,
                  loop_bound.max);
            result = ValueRange(init_range.min, loop_bound.max);
          } else {
            // Fall back to safe conservative estimate
            uint64_t step_size = step_range.min;

            // Use a reasonable upper bound based on the induction variable type
            uint64_t safe_max_iterations;
            if (init_range.max <= UINT32_MAX) {
              // i32-derived: limit to i32 range
              safe_max_iterations = (UINT32_MAX - init_range.max) / step_size;
            } else {
              // Conservative fallback
              safe_max_iterations = 10000;
            }

            // Check for overflow in the calculation
            if (step_size > 0 &&
                safe_max_iterations <= UINT64_MAX / step_size) {
              uint64_t step_increment = step_size * safe_max_iterations;
              if (init_range.max <= UINT64_MAX - step_increment) {
                uint64_t estimated_max = init_range.max + step_increment;
                result = ValueRange(init_range.min, estimated_max);
                TRACE("Conservative induction variable bound: [%llx, %llx]\n",
                      result.min, result.max);
              }
            }
          }
        }
      }
    }
  }

  return result;
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeLoopBound(
    OpIndex induction_var, const Block* loop_header) {
  // Find the loop exit condition by looking at successor blocks.
  auto successors = SuccessorBlocks(*loop_header, *input_graph_);
  for (const Block* successor : successors) {
    // Check if successor is outside the current loop by comparing loop headers.
    const Block* successor_loop_header = loop_finder_.GetLoopHeader(successor);
    if (successor_loop_header != loop_header) {
      // This successor is outside the loop - find the branch that leads to it.
      const Block* exit_block = FindLoopExitBlock(loop_header, successor);
      if (exit_block) {
        ValueRange bound =
            ExtractBoundFromExitCondition(induction_var, exit_block);
        if (!bound.IsUnknown()) {
          return bound;
        }
      }
    }
  }

  return ValueRange::Unknown();
}

const Block* WasmBoundsCheckAnalyzer::FindLoopExitBlock(
    const Block* loop_header, const Block* exit_target) {
  // Walk backwards from the exit target to find the block with the branch
  // condition.
  for (const Block* pred : exit_target->Predecessors()) {
    // Check if this predecessor is in the same loop as loop_header.
    const Block* pred_loop_header = loop_finder_.GetLoopHeader(pred);
    if (pred_loop_header == loop_header ||
        (pred->IsLoop() && pred == loop_header)) {
      // This predecessor is in the loop and branches to exit.
      const Operation& terminator = pred->LastOperation(*input_graph_);
      if (terminator.opcode == Opcode::kBranch) {
        return pred;
      }
    }
  }

  return nullptr;
}

WasmBoundsCheckAnalyzer::ValueRange
WasmBoundsCheckAnalyzer::ExtractBoundFromExitCondition(
    OpIndex induction_var, const Block* exit_block) {
  const Operation& terminator = exit_block->LastOperation(*input_graph_);
  if (terminator.opcode != Opcode::kBranch) {
    return ValueRange::Unknown();
  }

  const BranchOp& branch = terminator.Cast<BranchOp>();
  const Operation& condition_op = input_graph_->Get(branch.condition());

  auto comparison = condition_op.TryCast<ComparisonOp>();
  if (!comparison) {
    return ValueRange::Unknown();
  }

  // Check if the induction variable is involved in the comparison
  OpIndex bound_index = OpIndex::Invalid();
  bool induction_is_left = false;

  if (comparison->left() == induction_var) {
    bound_index = comparison->right();
    induction_is_left = true;
  } else if (comparison->right() == induction_var) {
    bound_index = comparison->left();
    induction_is_left = false;
  } else {
    return ValueRange::Unknown();
  }

  // Get the bound value
  ValueRange bound_range = GetRange(bound_index);
  if (!bound_range.IsConstant()) {
    return bound_range;  // Use the range even if not constant
  }

  uint64_t bound_value = bound_range.min;

  // Determine the actual bound based on the comparison type
  // Need to check which branch leads to loop exit vs continue
  const Block* true_target = branch.if_true;
  const Block* true_loop_header = loop_finder_.GetLoopHeader(true_target);
  const Block* exit_block_loop_header = loop_finder_.GetLoopHeader(exit_block);

  // exit_on_true means the true branch goes outside the loop
  bool exit_on_true = (true_loop_header != exit_block_loop_header);

  switch (comparison->kind) {
    case ComparisonOp::Kind::kUnsignedLessThan:
      // i < bound
      if (induction_is_left && exit_on_true) {
        // Loop exits when i < bound is true, so max value is bound-1
        return ValueRange(0, bound_value > 0 ? bound_value - 1 : 0);
      } else if (!induction_is_left && !exit_on_true) {
        // bound < i, loop exits when this is false (i <= bound)
        return ValueRange(0, bound_value);
      }
      break;

    case ComparisonOp::Kind::kUnsignedLessThanOrEqual:
      // i <= bound
      if (induction_is_left && exit_on_true) {
        return ValueRange(0, bound_value);
      }
      break;

    case ComparisonOp::Kind::kSignedLessThan:
    case ComparisonOp::Kind::kSignedLessThanOrEqual:
      // Handle signed comparisons similarly, but be careful about negative
      // bounds
      if (bound_value <= static_cast<uint64_t>(INT64_MAX)) {
        // Safe to treat as signed
        if (induction_is_left && exit_on_true) {
          uint64_t max_val =
              (comparison->kind == ComparisonOp::Kind::kSignedLessThan)
                  ? (bound_value > 0 ? bound_value - 1 : 0)
                  : bound_value;
          return ValueRange(0, max_val);
        }
      }
      break;

    default:
      break;
  }

  return ValueRange::Unknown();
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeChange(
    OpIndex index, const ChangeOp& op) {
  ValueRange input_range = GetRange(op.input());

  TRACE("AnalyzeChange %d %d -> [%llx, %llx]\n", index.id(), op.input().id(),
        input_range.min, input_range.max);

  switch (op.kind) {
    case ChangeOp::Kind::kZeroExtend: {
      // Zero extension preserves the value but we can constrain based on source
      // width
      if (op.from == WordRepresentation::Word32()) {
        // i32 -> i64 zero extension: result is definitely in [0, UINT32_MAX]
        ValueRange constrained_input = ValueRange(
            input_range.min,
            std::min(input_range.max, static_cast<uint64_t>(UINT32_MAX)));
        TRACE("ZeroExtend i32->i64: constrained to [%llx, %llx]\n",
              constrained_input.min, constrained_input.max);
        return constrained_input;
      }
      // For other widths, preserve the input range
      return input_range;
    }

    case ChangeOp::Kind::kSignExtend:
      // This is where signed values become unsigned!
      if (op.from == WordRepresentation::Word32()) {
        // i32 -> i64 sign extension
        //
        // For bounds checking purposes in Memory64, we want to maintain the
        // property that "i32-derived" values remain constrained. Even though
        // sign extension can create large 64-bit values from negative i32
        // values, for memory addressing we're typically interested in whether
        // the value can exceed 32-bit bounds.
        //
        // Strategy: If the input is constrained to 32-bit range, keep it
        // constrained rather than allowing sign extension to create large
        // 64-bit values.

        // Constrain input to valid i32 range first
        ValueRange constrained_input = ValueRange(
            input_range.min,
            std::min(input_range.max, static_cast<uint64_t>(UINT32_MAX)));

        TRACE(
            "SignExtend i32->i64: input [%llx, %llx] constrained to [%llx, "
            "%llx]\n",
            input_range.min, input_range.max, constrained_input.min,
            constrained_input.max);

        // For Memory64 bounds checking, we want to preserve the "i32-derived"
        // property So instead of doing actual sign extension, we keep the range
        // constrained to indicate this value came from an i32 source

        TRACE(
            "SignExtend i32->i64: preserving i32 constraint for bounds "
            "checking\n");
        return constrained_input;
      }

      // For other cases, fall back to conservative handling
      return ValueRange::Unknown();

    default:
      return input_range;
  }
}

WasmBoundsCheckAnalyzer::ValueRange WasmBoundsCheckAnalyzer::AnalyzeSelect(
    const SelectOp& select) {
  // For select(condition, vtrue, vfalse), we take the union of both possible
  // values
  ValueRange true_range = GetRange(select.vtrue());
  ValueRange false_range = GetRange(select.vfalse());

  return true_range.Union(false_range);
}

void WasmBoundsCheckAnalyzer::AnalyzeTrapIf(OpIndex index,
                                            const TrapIfOp& trap) {
  // Must be a memory bounds trap.
  if (trap.trap_id != TrapId::kTrapMemOutOfBounds || !trap.negated) {
    return;
  }

  // Condition must be an unsigned less than comparison.
  const Operation& cond_op = input_graph_->Get(trap.condition());
  auto comparison = cond_op.TryCast<ComparisonOp>();
  if (!comparison ||
      comparison->kind != ComparisonOp::Kind::kUnsignedLessThan) {
    return;
  }

  // Right operand should be a constant (kMaxMemory64Size - end_offset).
  const Operation& bound_op = input_graph_->Get(comparison->right());
  auto constant = bound_op.TryCast<ConstantOp>();
  if (!constant || constant->kind != ConstantOp::Kind::kWord64) {
    return;
  }

  uint64_t memory_bound = constant->word64();
  OpIndex index_op = comparison->left();

  // Get range from snapshot table - correct for current control flow path
  ValueRange index_range = GetRange(index_op);

  if (index_range.max < memory_bound) {
    // The index is always within bounds - we can eliminate this check.
    eliminable_bounds_checks_[index] = true;
    TRACE("Eliminated bounds check: i32 index always < large Memory64 bound\n");
    return;
  } else {
    TRACE(
        "Cannot eliminate bounds check: index max %llx >= memory bound %llx\n",
        index_range.max, memory_bound);
  }
}

void WasmBoundsCheckAnalyzer::AnalyzeBranch(const BranchOp& branch,
                                            const Block* current_block) {
  // Get the condition operation
  OpIndex condition_index = branch.condition();
  const Operation& condition_op = input_graph_->Get(condition_index);

  // Try to refine ranges based on comparison conditions
  if (auto comparison = condition_op.TryCast<ComparisonOp>()) {
    // Create separate snapshots for true and false branches
    CreateBranchSnapshots(*comparison, branch.if_true, branch.if_false);
  }
}

void WasmBoundsCheckAnalyzer::CreateBranchSnapshots(const ComparisonOp& comp,
                                                    const Block* true_block,
                                                    const Block* false_block) {
  OpIndex left_index = comp.left();
  OpIndex right_index = comp.right();

  TRACE("CreateBranchSnapshots: left_index=%d, right_index=%d\n",
        left_index.id(), right_index.id());

  // Seal the current snapshot first so we can read ranges from it
  auto current_snapshot = range_table_.Seal();

  // Now we can safely get ranges from the sealed snapshot
  range_table_.StartNewSnapshot(
      {current_snapshot});  // Temporarily start to read

  ValueRange left_range = GetRange(left_index);
  ValueRange right_range = GetRange(right_index);
  range_table_.Seal();  // Seal again to get the snapshot

  // Create true branch snapshot with refined ranges
  range_table_.StartNewSnapshot({current_snapshot});
  ApplyTrueBranchRefinement(comp, left_index, right_index, left_range,
                            right_range);
  auto true_snapshot = range_table_.Seal();
  block_snapshots_.emplace(true_block->index(), true_snapshot);

  // Create false branch snapshot with refined ranges
  range_table_.StartNewSnapshot({current_snapshot});
  ApplyFalseBranchRefinement(comp, left_index, right_index, left_range,
                             right_range);
  auto false_snapshot = range_table_.Seal();
  block_snapshots_.emplace(false_block->index(), false_snapshot);

  // Continue with current snapshot for next operations in this block
  range_table_.StartNewSnapshot({current_snapshot});
}

void WasmBoundsCheckAnalyzer::ApplyTrueBranchRefinement(
    const ComparisonOp& comp, OpIndex left_index, OpIndex right_index,
    const ValueRange& left_range, const ValueRange& right_range) {
  TRACE(
      "ApplyTrueBranchRefinement: left %d [%llx, %llx], right %d [%llx, "
      "%llx]\n",
      left_index.id(), left_range.min, left_range.max, right_index.id(),
      right_range.min, right_range.max);

  switch (comp.kind) {
    case ComparisonOp::Kind::kUnsignedLessThan: {
      // left < right (unsigned)
      // - left can be at most (right_max - 1)
      // - right must be at least (left_min + 1) if left_min < UINT64_MAX

      // Refine left: left_max = min(left_max, right_max - 1).
      if (right_range.max > 0) {
        ValueRange refined_left = ValueRange(
            left_range.min, std::min(left_range.max, right_range.max - 1));
        if (refined_left != left_range) {
          TRACE("TRUE branch: set range %d [%llx, %llx]\n", left_index.id(),
                refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        }
      }

      // Refine right: right_min = max(right_min, left_min + 1)
      if (left_range.min < UINT64_MAX) {
        ValueRange refined_right = ValueRange(
            std::max(right_range.min, left_range.min + 1), right_range.max);
        if (refined_right != right_range) {
          TRACE("TRUE branch: set range %d [%llx, %llx]\n", right_index.id(),
                refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        }
      }
      break;
    }

    case ComparisonOp::Kind::kUnsignedLessThanOrEqual: {
      // left <= right (unsigned)
      // True branch:
      // - left can be at most right_max
      // - right must be at least left_min

      // Refine left: left_max = min(left_max, right_max)
      ValueRange refined_left =
          ValueRange(left_range.min, std::min(left_range.max, right_range.max));

      if (refined_left != left_range) {
        TRACE("TRUE branch: set range %d [%llx, %llx]\n", left_index.id(),
              refined_left.min, refined_left.max);
        SetRange(left_index, refined_left);
      }

      // Refine right: right_min = max(right_min, left_min)
      ValueRange refined_right = ValueRange(
          std::max(right_range.min, left_range.min), right_range.max);

      if (refined_right != right_range) {
        TRACE("TRUE branch: set range %d [%llx, %llx]\n", right_index.id(),
              refined_right.min, refined_right.max);
        SetRange(right_index, refined_right);
      }
      break;
    }

    case ComparisonOp::Kind::kEqual: {
      // left == right (true branch)
      // Both must have the intersection of their ranges
      ValueRange intersection = left_range.Intersect(right_range);

      if (intersection != left_range) {
        TRACE("TRUE branch (equal): set range %d [%llx, %llx]\n",
              left_index.id(), intersection.min, intersection.max);
        SetRange(left_index, intersection);
      }

      if (intersection != right_range) {
        TRACE("TRUE branch (equal): set range %d [%llx, %llx]\n",
              right_index.id(), intersection.min, intersection.max);
        SetRange(right_index, intersection);
      }
      break;
    }

    case ComparisonOp::Kind::kSignedLessThan: {
      // We know this comparison was signed, so interpret ranges as signed
      // then convert the refined ranges back to unsigned interpretation

      // Only handle the "safe" case where values are non-negative
      if (left_range.max <= static_cast<uint64_t>(INT64_MAX) &&
          right_range.max <= static_cast<uint64_t>(INT64_MAX)) {
        // Treat as signed for comparison logic
        int64_t left_min_signed = static_cast<int64_t>(left_range.min);
        int64_t left_max_signed = static_cast<int64_t>(left_range.max);
        int64_t right_min_signed = static_cast<int64_t>(right_range.min);
        int64_t right_max_signed = static_cast<int64_t>(right_range.max);

        // Apply signed comparison refinement
        if (right_max_signed > 0) {
          ValueRange refined_left = ValueRange::FromSignedRange(
              left_min_signed, std::min(left_max_signed, right_max_signed - 1));
          if (refined_left != left_range) {
            TRACE("TRUE branch: set range %d [%llx, %llx]\n", left_index.id(),
                  refined_left.min, refined_left.max);
            SetRange(left_index, refined_left);
          }
        }

        if (left_min_signed < INT64_MAX) {
          int64_t refined_right_min =
              std::max(right_min_signed, left_min_signed + 1);
          ValueRange refined_right =
              ValueRange::FromSignedRange(refined_right_min, right_max_signed);
          if (refined_right != right_range) {
            TRACE("TRUE branch: set range %d [%llx, %llx]\n", right_index.id(),
                  refined_right.min, refined_right.max);
            SetRange(right_index, refined_right);
          }
        }
      }
      break;
    }

    case ComparisonOp::Kind::kSignedLessThanOrEqual: {
      // left <= right (signed)
      // We know this comparison was signed, so interpret ranges as signed
      // then convert the refined ranges back to unsigned interpretation

      // Only handle the "safe" case where values are non-negative
      if (left_range.max <= static_cast<uint64_t>(INT64_MAX) &&
          right_range.max <= static_cast<uint64_t>(INT64_MAX)) {
        // Treat as signed for comparison logic
        int64_t left_min_signed = static_cast<int64_t>(left_range.min);
        int64_t left_max_signed = static_cast<int64_t>(left_range.max);
        int64_t right_min_signed = static_cast<int64_t>(right_range.min);
        int64_t right_max_signed = static_cast<int64_t>(right_range.max);

        // Apply signed comparison refinement for left <= right
        // - left can be at most right_max
        // - right must be at least left_min

        // Refine left: left_max = min(left_max, right_max)
        ValueRange refined_left = ValueRange::FromSignedRange(
            left_min_signed, std::min(left_max_signed, right_max_signed));
        if (refined_left != left_range) {
          TRACE("TRUE branch: set range %d [%llx, %llx]\n", left_index.id(),
                refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        }

        // Refine right: right_min = max(right_min, left_min)
        ValueRange refined_right = ValueRange::FromSignedRange(
            std::max(right_min_signed, left_min_signed), right_max_signed);
        if (refined_right != right_range) {
          TRACE("TRUE branch: set range %d [%llx, %llx]\n", right_index.id(),
                refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        }
      }
      break;
    }
  }
}

void WasmBoundsCheckAnalyzer::ApplyFalseBranchRefinement(
    const ComparisonOp& comp, OpIndex left_index, OpIndex right_index,
    const ValueRange& left_range, const ValueRange& right_range) {
  TRACE(
      "ApplyFalseBranchRefinement: left %d [%llx, %llx], right %d [%llx, "
      "%llx]\n",
      left_index.id(), left_range.min, left_range.max, right_index.id(),
      right_range.min, right_range.max);

  switch (comp.kind) {
    case ComparisonOp::Kind::kUnsignedLessThan: {
      // !(left < right) means left >= right (unsigned)
      // False branch:
      // - left must be at least right_min
      // - right can be at most left_max

      // Refine left: left_min = max(left_min, right_min)
      ValueRange refined_left =
          ValueRange(std::max(left_range.min, right_range.min), left_range.max);

      if (refined_left != left_range) {
        TRACE("FALSE branch: set range %d [%llx, %llx]\n", left_index.id(),
              refined_left.min, refined_left.max);
        SetRange(left_index, refined_left);
      }

      // Refine right: right_max = min(right_max, left_max)
      ValueRange refined_right = ValueRange(
          right_range.min, std::min(right_range.max, left_range.max));

      if (refined_right != right_range) {
        TRACE("FALSE branch: set range %d [%llx, %llx]\n", right_index.id(),
              refined_right.min, refined_right.max);
        SetRange(right_index, refined_right);
      }
      break;
    }

    case ComparisonOp::Kind::kUnsignedLessThanOrEqual: {
      // !(left <= right) means left > right (unsigned)
      // False branch:
      // - left must be at least (right_min + 1) if right_min < UINT64_MAX
      // - right can be at most (left_max - 1) if left_max > 0

      // Refine left: left_min = max(left_min, right_min + 1)
      if (right_range.min < UINT64_MAX) {
        ValueRange refined_left = ValueRange(
            std::max(left_range.min, right_range.min + 1), left_range.max);

        if (refined_left != left_range) {
          TRACE("FALSE branch: set range %d [%llx, %llx]\n", left_index.id(),
                refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        }
      }

      // Refine right: right_max = min(right_max, left_max - 1)
      if (left_range.max > 0) {
        ValueRange refined_right = ValueRange(
            right_range.min, std::min(right_range.max, left_range.max - 1));

        if (refined_right != right_range) {
          TRACE("FALSE branch: set range %d [%llx, %llx]\n", right_index.id(),
                refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        }
      }
      break;
    }

    case ComparisonOp::Kind::kEqual: {
      // !(left == right) means left != right (false branch)
      // This is harder to refine unless ranges are very specific
      // For now, we can only refine if one range is a single constant

      if (left_range.IsConstant()) {
        uint64_t left_const = left_range.min;
        // If left is constant, right cannot be that constant
        if (right_range.min == left_const && right_range.max == left_const) {
          // right range becomes empty - this path is impossible
          // We could set an empty range, but for now just don't refine
        } else if (right_range.min == left_const) {
          // Exclude the constant from the beginning of right's range
          ValueRange refined_right =
              ValueRange(left_const + 1, right_range.max);
          TRACE("FALSE branch (not equal): set range %d [%llx, %llx]\n",
                right_index.id(), refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        } else if (right_range.max == left_const) {
          // Exclude the constant from the end of right's range
          ValueRange refined_right =
              ValueRange(right_range.min, left_const - 1);
          TRACE("FALSE branch (not equal): set range %d [%llx, %llx]\n",
                right_index.id(), refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        }
      }

      if (right_range.IsConstant()) {
        uint64_t right_const = right_range.min;
        // Similar logic for when right is constant
        if (left_range.min == right_const && left_range.max == right_const) {
          // left range becomes empty - this path is impossible
        } else if (left_range.min == right_const) {
          ValueRange refined_left = ValueRange(right_const + 1, left_range.max);
          TRACE("FALSE branch (not equal): set range %d [%llx, %llx]\n",
                left_index.id(), refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        } else if (left_range.max == right_const) {
          ValueRange refined_left = ValueRange(left_range.min, right_const - 1);
          TRACE("FALSE branch (not equal): set range %d [%llx, %llx]\n",
                left_index.id(), refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        }
      }
      break;
    }

    case ComparisonOp::Kind::kSignedLessThan: {
      // !(left < right) means left >= right (signed)
      // We know this comparison was signed, so interpret ranges as signed
      // then convert the refined ranges back to unsigned interpretation

      // Only handle the "safe" case where values are non-negative
      if (left_range.max <= static_cast<uint64_t>(INT64_MAX) &&
          right_range.max <= static_cast<uint64_t>(INT64_MAX)) {
        // Treat as signed for comparison logic
        int64_t left_min_signed = static_cast<int64_t>(left_range.min);
        int64_t left_max_signed = static_cast<int64_t>(left_range.max);
        int64_t right_min_signed = static_cast<int64_t>(right_range.min);
        int64_t right_max_signed = static_cast<int64_t>(right_range.max);

        // Apply signed comparison refinement for !(left < right) => left >=
        // right
        // - left must be at least right_min
        // - right can be at most left_max

        // Refine left: left_min = max(left_min, right_min)
        ValueRange refined_left = ValueRange::FromSignedRange(
            std::max(left_min_signed, right_min_signed), left_max_signed);
        if (refined_left != left_range) {
          TRACE("FALSE branch: set range %d [%llx, %llx]\n", left_index.id(),
                refined_left.min, refined_left.max);
          SetRange(left_index, refined_left);
        }

        // Refine right: right_max = min(right_max, left_max)
        ValueRange refined_right = ValueRange::FromSignedRange(
            right_min_signed, std::min(right_max_signed, left_max_signed));
        if (refined_right != right_range) {
          TRACE("FALSE branch: set range %d [%llx, %llx]\n", right_index.id(),
                refined_right.min, refined_right.max);
          SetRange(right_index, refined_right);
        }
      }
      break;
    }

    case ComparisonOp::Kind::kSignedLessThanOrEqual: {
      // !(left <= right) means left > right (signed)
      // We know this comparison was signed, so interpret ranges as signed
      // then convert the refined ranges back to unsigned interpretation

      // Only handle the "safe" case where values are non-negative
      if (left_range.max <= static_cast<uint64_t>(INT64_MAX) &&
          right_range.max <= static_cast<uint64_t>(INT64_MAX)) {
        // Treat as signed for comparison logic
        int64_t left_min_signed = static_cast<int64_t>(left_range.min);
        int64_t left_max_signed = static_cast<int64_t>(left_range.max);
        int64_t right_min_signed = static_cast<int64_t>(right_range.min);
        int64_t right_max_signed = static_cast<int64_t>(right_range.max);

        // Apply signed comparison refinement for !(left <= right) => left >
        // right
        // - left must be at least (right_min + 1) if right_min < INT64_MAX
        // - right can be at most (left_max - 1) if left_max > INT64_MIN

        // Refine left: left_min = max(left_min, right_min + 1)
        if (right_min_signed < INT64_MAX) {
          ValueRange refined_left = ValueRange::FromSignedRange(
              std::max(left_min_signed, right_min_signed + 1), left_max_signed);
          if (refined_left != left_range) {
            TRACE("FALSE branch: set range %d [%llx, %llx]\n", left_index.id(),
                  refined_left.min, refined_left.max);
            SetRange(left_index, refined_left);
          }
        }

        // Refine right: right_max = min(right_max, left_max - 1)
        if (left_max_signed > INT64_MIN) {
          ValueRange refined_right = ValueRange::FromSignedRange(
              right_min_signed,
              std::min(right_max_signed, left_max_signed - 1));
          if (refined_right != right_range) {
            TRACE("FALSE branch: set range %d [%llx, %llx]\n", right_index.id(),
                  refined_right.min, refined_right.max);
            SetRange(right_index, refined_right);
          }
        }
      }
      break;
    }
  }
}

}  // namespace v8::internal::compiler::turboshaft

#undef TRACE
