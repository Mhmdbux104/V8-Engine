// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_JS_TYPE_HINT_LOWERING_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_JS_TYPE_HINT_LOWERING_REDUCER_H_

#include "src/compiler/js-heap-broker.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <typename Next>
class JSTypeHintLoweringReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  OpIndex REDUCE(JSBinop)(V<Tagged> left, V<Tagged> right, OpIndex frame_state,
                          JSBinopOp::Kind kind,
                          FeedbackSource const& feedback) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceJSBinop(left, right, frame_state, kind, feedback);
    }
    if (ShouldSkipOptimizationStep()) goto no_change;

    switch (kind) {
      case JSBinopOp::Kind::kAdd:
      case JSBinopOp::Kind::kSubtract:
      case JSBinopOp::Kind::kMultiply: {
        Lowering lowering = LowerJSBinop(left, right, kind, feedback);
        if (lowering.is_success) return lowering.value;
        goto no_change;
      }
      default:
        goto no_change;
    }
  }

 private:
  struct Lowering {
    bool is_success;
    OpIndex value = OpIndex::Invalid();

    template <typename T>
    Lowering(V<T> idx)  // NOLINT(runtime/explicit)
        : is_success(true), value(idx) {
      DCHECK(idx.valid());
    }
    Lowering(OpIndex idx)  // NOLINT(runtime/explicit)
        : is_success(true), value(idx) {
      DCHECK(idx.valid());
    }
    Lowering(bool is_success, OpIndex value)
        : is_success(is_success), value(value) {
      DCHECK_IMPLIES(is_success, value.valid());
    }
    static Lowering Failure() { return {false, OpIndex::Invalid()}; }
  };
  Lowering LowerJSBinop(V<Tagged> left, V<Tagged> right, JSBinopOp::Kind kind,
                        FeedbackSource const& feedback) {
    BinaryOperationHint hint = broker_->GetFeedbackForBinaryOperation(feedback);
    if (!BinaryOperationHintIsNumber(hint)) return Lowering::Failure();
    return __ SpeculativeNumberBinop(
        left, right, kind, SpeculativeHintFromBinopHint(hint), feedback);
  }

  bool BinaryOperationHintIsNumber(BinaryOperationHint hint) {
    switch (hint) {
      case BinaryOperationHint::kSignedSmall:
      case BinaryOperationHint::kSignedSmallInputs:
      case BinaryOperationHint::kNumber:
      case BinaryOperationHint::kNumberOrOddball:
      case BinaryOperationHint::kBigInt:
      case BinaryOperationHint::kBigInt64:
        return true;
      case BinaryOperationHint::kString:
      case BinaryOperationHint::kNone:
      case BinaryOperationHint::kAny:
        return false;
    }
  }

  SpeculativeNumberBinopOp::NumberOrBigintOperationHint
  SpeculativeHintFromBinopHint(BinaryOperationHint hint) {
    using Hint = SpeculativeNumberBinopOp::NumberOrBigintOperationHint;
    switch (hint) {
      case BinaryOperationHint::kSignedSmall:
        return Hint::kSignedSmall;
      case BinaryOperationHint::kSignedSmallInputs:
        return Hint::kSignedSmallInputs;
      case BinaryOperationHint::kNumber:
        return Hint::kNumber;
      case BinaryOperationHint::kNumberOrOddball:
        return Hint::kNumberOrOddball;
      case BinaryOperationHint::kBigInt:
        return Hint::kBigInt;
      case BinaryOperationHint::kBigInt64:
        return Hint::kBigInt64;
      case BinaryOperationHint::kString:
      case BinaryOperationHint::kNone:
      case BinaryOperationHint::kAny:
        UNREACHABLE();
    }
  }

  JSHeapBroker* broker_ = PipelineData::Get().broker();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_JS_TYPE_HINT_LOWERING_REDUCER_H_
