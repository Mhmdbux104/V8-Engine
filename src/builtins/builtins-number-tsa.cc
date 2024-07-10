// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/number-builtins-reducer-inl.h"
#include "src/codegen/turboshaft-builtins-assembler-inl.h"

namespace v8::internal {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

#if 0
template <typename Next>
class NumberBuiltinsReducer : public Next {
 public:
  BUILTIN_REDUCER(NumberBuiltins)

  V<Object> BitwiseNot(V<Context> context, V<Object> input, FeedbackCollector* feedback) {
    Label<Object> done(this);
    Label<Word32> if_number(this);
    Label<BigInt> if_bigint(this);
      __ template TaggedToWord32OrBigIntImpl<Object::Conversion::kToNumeric>(context, input,
        IsKnownTaggedPointer::kNo, if_number, &if_bigint, nullptr, feedback);

    // Number case.
    if(BIND(if_number, w32)) {
      V<Number> temp = __ ConvertInt32ToNumber(__ Word32BitwiseNot(w32));
      IF(__ IsSmi(temp)) {
        __ DebugPrint(__ WordPtrConstant(0));
        __ CombineFeedback(feedback, BinaryOperationFeedback::kSignedSmall);
      } ELSE {
        __ DebugPrint(__ WordPtrConstant(1));
        __ CombineFeedback(feedback, BinaryOperationFeedback::kNumber);
      }
      GOTO(done, temp);
    }

    // BigInt case.
    if(BIND(if_bigint, bi)) {
      __ DebugPrint(__ WordPtrConstant(2));
      __ CombineFeedback(feedback, BinaryOperationFeedback::kBigInt);
      GOTO(done, __ CallRuntime_BigIntUnaryOp(isolate_, context, bi, ::Operation::kBitwiseNot));
    }

    BIND(done, result);
    return result;
  }

  private:
  Isolate* isolate_ = __ data()->isolate();
};
#endif

class NumberBuiltinsAssemblerTS
    : public TurboshaftBuiltinsAssembler<NumberBuiltinsReducer> {
 public:
  using Base = TurboshaftBuiltinsAssembler;

  using Base::Asm;
  using Base::Base;
};

// #ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS
#if 1

TS_BUILTIN(BitwiseNot_WithFeedback, NumberBuiltinsAssemblerTS) {
  V<Object> value = Parameter<Object>(Descriptor::kValue);
  V<Context> context = Parameter<Context>(Descriptor::kContext);
  V<FeedbackVector> feedback_vector =
      Parameter<FeedbackVector>(Descriptor::kFeedbackVector);
  V<WordPtr> slot = Parameter<WordPtr>(Descriptor::kSlot);

  FeedbackCollector* feedback = nullptr;
  USE(feedback_vector);
  USE(slot);

  V<Object> result = __ BitwiseNot(context, value, feedback);
  Return(result);
}

#endif  // V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal
