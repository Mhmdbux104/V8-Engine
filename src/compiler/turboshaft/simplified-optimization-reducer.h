// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Next>
class SimplifiedOptimizationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(SimplifiedOptimization)

  V<Untagged> REDUCE(TruncateJSPrimitiveToUntagged)(
      V<JSPrimitive> input, TruncateJSPrimitiveToUntaggedOp::UntaggedKind kind,
      TruncateJSPrimitiveToUntaggedOp::InputAssumptions input_assumptions) {
    if (const ConvertUntaggedToJSPrimitiveOp* convert =
            matcher_.TryCast<ConvertUntaggedToJSPrimitiveOp>(input)) {
      if (input_assumptions == TruncateJSPrimitiveToUntaggedOp::
                                   InputAssumptions::kNumberOrOddball &&
          convert->kind == ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::
                               kHeapNumberOrUndefined) {
        // There is an unnecessary convertion to JSPrimitive. We'll bypass it
        // and simply to an untagged conversion/truncation.
        switch (multi(convert->input_rep, kind)) {
          case multi(RegisterRepresentation::Float64(),
                     TruncateJSPrimitiveToUntaggedOp::UntaggedKind::kInt32):
            std::cout << "did a thing\n";
            return __ JSTruncateFloat64ToWord32(
                V<Float64>::Cast(convert->input()));
          default:
            // TODO(dmercadier): support more cases.
            break;
        }
      }
    }

    return Next::ReduceTruncateJSPrimitiveToUntagged(input, kind,
                                                     input_assumptions);
  }

  V<Word> REDUCE(WordBinopDeoptOnOverflow)(
      V<Word> left, V<Word> right, V<FrameState> frame_state,
      WordBinopDeoptOnOverflowOp::Kind kind, WordRepresentation rep,
      FeedbackSource feedback, CheckForMinusZeroMode mode) {
    if (WordBinopDeoptOnOverflowOp::IsCommutative(kind) &&
        matcher_.Is<ConstantOp>(left) && !matcher_.Is<ConstantOp>(right)) {
      return ReduceWordBinopDeoptOnOverflow(right, left, frame_state, kind, rep,
                                            feedback, mode);
    }

    // Trying to remove unnecessary checks for minus 0 in multiplications. Note
    // that the only way to get a -0 here is if we have a negative number
    // multiplied by 0.
    if (mode == CheckForMinusZeroMode::kCheckForMinusZero &&
        kind == WordBinopDeoptOnOverflowOp::Kind::kSignedMul) {
      int32_t cst;
      if ((matcher_.MatchIntegralWord32Constant(left, &cst) && cst > 0) ||
          (matcher_.MatchIntegralWord32Constant(right, &cst) && cst > 0)) {
        // At least one side is strictly positive ==> this multiplication cannot
        // produce -0.
        return Next::ReduceWordBinopDeoptOnOverflow(
            left, right, frame_state, kind, rep, feedback,
            CheckForMinusZeroMode::kDontCheckForMinusZero);
      }
    }

    return Next::ReduceWordBinopDeoptOnOverflow(left, right, frame_state, kind,
                                                rep, feedback, mode);
  }

 private:
  const OperationMatcher& matcher_ = __ matcher();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_
