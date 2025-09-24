// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/wasm-bounds-check-elimination-analyzer.h"

#define TRACE(...)                                                          \
  do {                                                                      \
    if (v8_flags.trace_wasm_bounds_checks_elimination) PrintF(__VA_ARGS__); \
  } while (false)

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

// Simple reducer that eliminates bounds checks based on pre-computed analysis
template <typename Next>
class WasmBoundsCheckEliminationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(WasmBoundsCheckElimination)

  explicit WasmBoundsCheckEliminationReducer() : Next() {}

  OpIndex REDUCE(TrapIf)(V<Word32> condition, OptionalV<FrameState> frame_state,
                         bool negated, TrapId trap_id) {
    // Check if this bounds check can be eliminated based on pre-computed
    // analysis
    if (trap_id == TrapId::kTrapMemOutOfBounds && negated) {
      OpIndex current_index = __ current_operation_origin();
      if (analyzer_->CanEliminateBoundsCheck(current_index)) {
        TRACE("Eliminate bounds checking at TrapIf at %d\n",
              current_index.id());
        // Eliminate the trap - return invalid OpIndex to indicate removal
        return OpIndex::Invalid();
      }
    }

    return Next::ReduceTrapIf(condition, frame_state, negated, trap_id);
  }

 private:
  const WasmBoundsCheckAnalyzer* analyzer_ =
      __ data() -> wasm_bounds_check_analyzer();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BOUNDS_CHECK_ELIMINATION_REDUCER_H_
