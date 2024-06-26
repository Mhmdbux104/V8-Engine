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
            matcher.TryCast<ConvertUntaggedToJSPrimitiveOp>(input)) {
      if (input_assumptions == TruncateJSPrimitiveToUntaggedOp::
                                   InputAssumptions::kNumberOrOddball &&
          convert->kind == ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::
                               kHeapNumberOrUndefined) {
        // There is an unnecessary convertion to JSPrimitive. We'll bypass it
        // and simply to an untagged conversion/truncation.
        switch (multi(convert->input_rep, kind)) {
          case multi(RegisterRepresentation::Float64(),
                     TruncateJSPrimitiveToUntaggedOp::UntaggedKind::kInt32):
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

  const OperationMatcher& matcher = __ matcher();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_
