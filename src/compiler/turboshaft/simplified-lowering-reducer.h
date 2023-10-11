// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

// This is a temporary SimplifiedLoweringReducer that just replaces JS
// operations by Simplified operations, without doing any clever analysis. It
// should eventually be replaced by a "proper" SimplifiedLowering.

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Next>
class SimplifiedLoweringReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  V<Object> REDUCE(SpeculativeNumberBinop)(
      V<Object> left, V<Object> right, JSBinopOp::Kind kind,
      SpeculativeNumberBinopOp::NumberOrBigintOperationHint hint,
      FeedbackSource const& feedback) {
    if (hint !=
        SpeculativeNumberBinopOp::NumberOrBigintOperationHint::kSignedSmall) {
      UNIMPLEMENTED();
    }
    OverflowCheckedBinopOp::Kind ovf_binop_kind;
    switch (kind) {
      case SpeculativeNumberBinopOp::Kind::kAdd:
        ovf_binop_kind = OverflowCheckedBinopOp::Kind::kSignedAdd;
        break;
      case SpeculativeNumberBinopOp::Kind::kSubtract:
        ovf_binop_kind = OverflowCheckedBinopOp::Kind::kSignedSub;
        break;
      case SpeculativeNumberBinopOp::Kind::kMultiply:
        ovf_binop_kind = OverflowCheckedBinopOp::Kind::kSignedMul;
        break;
      default:
        UNIMPLEMENTED();
    }

    OpIndex frame_state = __ current_frame_state();
    V<Word32> left_int = __ ConvertJSPrimitiveToUntaggedOrDeopt(
        left, frame_state,
        ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind::kSmi,
        ConvertJSPrimitiveToUntaggedOrDeoptOp::UntaggedKind::kInt32,
        CheckForMinusZeroMode::kDontCheckForMinusZero, feedback);
    V<Word32> right_int = __ ConvertJSPrimitiveToUntaggedOrDeopt(
        right, frame_state,
        ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind::kSmi,
        ConvertJSPrimitiveToUntaggedOrDeoptOp::UntaggedKind::kInt32,
        CheckForMinusZeroMode::kDontCheckForMinusZero, feedback);
    OpIndex result_with_ovf = __ OverflowCheckedBinop(
        left_int, right_int, ovf_binop_kind, WordRepresentation::Word32());
    V<Word32> overflow =
        __ Projection(result_with_ovf, 1, RegisterRepresentation::Word32());
    __ DeoptimizeIf(overflow, frame_state, DeoptimizeReason::kOverflow,
                    feedback);

    V<Word32> result =
        __ Projection(result_with_ovf, 0, RegisterRepresentation::Word32());
    return __ ConvertUntaggedToJSPrimitive(
        result, ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kSmi,
        RegisterRepresentation::Word32(),
        ConvertUntaggedToJSPrimitiveOp::InputInterpretation::kSigned,
        CheckForMinusZeroMode::kDontCheckForMinusZero);
  }

 private:
  Isolate* isolate_ = PipelineData::Get().isolate();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_
