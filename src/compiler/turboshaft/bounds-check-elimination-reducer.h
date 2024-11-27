// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_BOUNDS_CHECK_ELIMINATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_BOUNDS_CHECK_ELIMINATION_REDUCER_H_

#include "src/compiler/turbofan-graph-visualizer.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph-visualizer.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/range-analysis.h"
#include "src/compiler/turboshaft/representations.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <typename Next>
class BoundsCheckEliminationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(BoundsCheckElimination)

  void Analyze() {
    DCHECK(v8_flags.turboshaft_bounds_check_elimination);
    const Graph& input_graph = __ input_graph();
    Zone* zone = __ phase_zone();
    ranges_ = RangeAnalysis::Run(input_graph, zone);

#if 0
#ifdef DEBUG
    ranges_.PrintToHtml("range-analysis-results.html");
    ranges_.Print(std::cout, {9, 71, 116});
#endif
#endif

    if (__ data()->info()->trace_turbo_json()) {
      TurboJsonFile json_of(__ data()->info(), std::ios_base::app);
      // We append this as custom data to the previous graph (the input graph of
      // this phase).
      PrintTurboshaftCustomDataPerOperation(
          json_of, "Ranges", input_graph,
          [&](std::ostream& stream, const Graph& graph, OpIndex index) -> bool {
            const Operation& op = graph.Get(index);
            if (!IsBlockTerminator(op.opcode)) {
              OpIndex next_index = graph.NextIndex(index);
              const auto output_range = ranges_.GetAt(index, next_index);
              stream << output_range << " = " << OpcodeName(op.opcode) << "(";
            } else {
              stream << OpcodeName(op.opcode) << "(";
            }
            for (int i = 0; i < op.input_count; ++i) {
              if (i != 0) stream << ", ";
              const auto range = ranges_.GetAt(op.input(i), index);
              stream << range;
            }
            stream << ")";
            return true;
          });
    }
  }

  V<Word32> REDUCE_INPUT_GRAPH(Comparison)(V<Word32> ig_index,
                                           const ComparisonOp& op) {
    const auto& comparison_range =
        ranges_.GetAt(ig_index, __ input_graph().NextIndex(ig_index));
    if (auto constant_opt = comparison_range.TryGetNumericConstant()) {
      DCHECK(*constant_opt == 0 || *constant_opt == 1);
      return __ Word32Constant(*constant_opt);
    }
    return Next::ReduceInputGraphComparison(ig_index, op);
  }

  V<None> REDUCE_INPUT_GRAPH(DeoptimizeIf)(V<None> ig_index,
                                           const DeoptimizeIfOp& op) {
    const auto& condition_range = ranges_.GetAt(op.condition(), ig_index);
    TRACE_AA("Processing " << ig_index << ":DeoptimizeIf"
                           << (op.negated ? "Not(" : "(") << op.condition()
                           << ": " << condition_range << ") ... ");
    if (condition_range.IsNumeric()) {
      Word32Type type = condition_range.GetNumeric();
      if (auto constant = type.try_get_constant()) {
        if ((*constant == 0) == op.negated) {
          // DeoptimizeIf(1) => Deoptimize
          // DeoptimizeIfNot(0) => Deoptimize
          TRACE_AA("replacing with unconditional Deoptimize.\n");
          __ Deoptimize(__ MapToNewGraph(op.frame_state()), op.parameters);
          return {};
        } else {
          // DeoptimizeIf(0) => nop
          // DeoptimizeIfNot(1) => nop
          TRACE_AA("removing.\n");
          return {};
        }
      }
    }

    TRACE_AA("keeping unchanged.\n");
    return Next::ReduceInputGraphDeoptimizeIf(ig_index, op);
  }

 private:
  RangeAnalysisResult ranges_;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BOUNDS_CHECK_ELIMINATION_REDUCER_H_
