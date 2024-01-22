// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/machine-optimization-reducer.h"

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/copying-phase.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/opmasks.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/required-optimization-reducer.h"
#include "src/compiler/turboshaft/variable-reducer.h"
#include "test/unittests/compiler/turboshaft/reducer-test.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

class MachineOptimizationReducerTest : public ReducerTest {};

TEST_F(MachineOptimizationReducerTest, FoldInt32TruncationIntoTaggedLoad) {
  auto test = CreateFromGraph(1, [](auto& Asm) {
    V<Tagged> x = __ Load(Asm.GetParameter(0), {}, LoadOp::Kind::TaggedBase(),
    MemoryRepresentation::AnyTagged(), RegisterRepresentation::Tagged(), 0);
    V<WordPtr> y = __ BitcastTaggedToWordPtrForTagAndSmiBits(x);
    V<Word32> result = __ TruncateWordPtrToWord32(y);
    Asm.Capture(result, "result");
    __ Return(result);
  });

  test.PrintGraphForTurbolizer("before");
  test.Run<MachineOptimizationReducer, VariableReducer, RequiredOptimizationReducer>();
  test.PrintGraphForTurbolizer("after");

  ASSERT_TRUE(test.GetCapture("result").template Contains<LoadOp>());
}

#if 0
TEST_F(MachineOptimizationReducerTest, SafeIntegerAdd) {
  auto test = CreateFromGraph(1, [](auto& Asm) {
    V<Word32> a = __ Word32BitwiseOr(1084, 0xABCDEF);
    V<Word64> b = __ ChangeInt32ToInt64(a);
    V<Tagged> c = __ BitcastWordPtrToSmi(b);
    V<Word64> d = __ BitcastTaggedToWordPtr(c);
    Asm.Capture(d, "bitcast-result");
    V<Word32> e = __ TruncateWord64ToWord32(d);
    __ Return(e);
  });

  test.PrintGraphForTurbolizer("before");
  test.Run<MachineOptimizationReducer, VariableReducer, RequiredOptimizationReducer>();
  test.PrintGraphForTurbolizer("after");

//  const auto& output = test.GetCapture("SpeculativeNumberBinop");
//  ASSERT_TRUE(output.template Contains<Opmask::kOverflowCheckedWord32Add>());
  ASSERT_FALSE(true);
}
#endif

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft
