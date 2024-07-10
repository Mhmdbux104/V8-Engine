// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/turboshaft-builtins-assembler-inl.h"

namespace v8::internal {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

template <typename Next>
class NumberBuiltinsReducer : public Next {
 public:
  BUILTIN_REDUCER(NumberBuiltins)

  V<Object> BitwiseNot(V<Context> context, V<Object> input,
                       FeedbackCollector* feedback) {
    Label<Object> done(this);
    Label<Word32> if_number(this);
    Label<BigInt> if_bigint(this);
    __ template TaggedToWord32OrBigIntImpl<Object::Conversion::kToNumeric>(
        context, input, IsKnownTaggedPointer::kNo, if_number, &if_bigint,
        nullptr, feedback);

    // Number case.
    if (BIND(if_number, w32)) {
      V<Number> temp = __ ConvertInt32ToNumber(__ Word32BitwiseNot(w32));
      IF (__ IsSmi(temp)) {
        __ DebugPrint(__ WordPtrConstant(0));
        __ CombineFeedback(feedback, BinaryOperationFeedback::kSignedSmall);
      } ELSE {
        __ DebugPrint(__ WordPtrConstant(1));
        __ CombineFeedback(feedback, BinaryOperationFeedback::kNumber);
      }
      GOTO(done, temp);
    }

    // BigInt case.
    if (BIND(if_bigint, bi)) {
      __ DebugPrint(__ WordPtrConstant(2));
      __ CombineFeedback(feedback, BinaryOperationFeedback::kBigInt);
      GOTO(done, __ CallRuntime_BigIntUnaryOp(isolate_, context, bi,
                                              ::Operation::kBitwiseNot));
    }

    BIND(done, result);
    return result;
  }

 private:
  Isolate* isolate_ = __ data() -> isolate();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal
