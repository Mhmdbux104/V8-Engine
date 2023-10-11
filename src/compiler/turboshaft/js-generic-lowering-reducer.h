// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_JS_GENERIC_LOWERING_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_JS_GENERIC_LOWERING_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

// JSGenericLoweringReducer replaces JS operations with Builtin calls.
// The idea being that if a JS operation is still in the pipel

template <typename Next>
class JSGenericLoweringReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  OpIndex REDUCE(JSBinop)(V<Tagged> left, V<Tagged> right, OpIndex frame_state,
                          JSBinopOp::Kind kind,
                          FeedbackSource const& feedback) {
    switch (kind) {
#define CASE(name)                                                           \
  case JSBinopOp::Kind::k##name:                                             \
    if (v8_flags.turbo_collect_feedback_in_generic_lowering) {               \
      OpIndex slot = __ UintPtrConstant(feedback.slot.ToInt());              \
      return __ CallBuiltin_JS##name##WithFeedback(                          \
          isolate_, __ NoContextConstant(), left, right, frame_state, slot); \
    } else {                                                                 \
      return __ CallBuiltin_JS##name(isolate_, __ NoContextConstant(), left, \
                                     right, frame_state);                    \
    }
      JS_BINOP_LIST(CASE)
#undef CASE
    }
  }

 private:
  Isolate* isolate_ = PipelineData::Get().isolate();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_JS_GENERIC_LOWERING_REDUCER_H_
