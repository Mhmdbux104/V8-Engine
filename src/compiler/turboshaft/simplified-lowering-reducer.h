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

  OpIndex REDUCE(StackCheck)(OpIndex frame_state, StackCheckKind kind) {
    // TODO(dmercadier): this should be lowered later in the pipeline.
    OpIndex limit = __ LoadOffHeap(
        __ ExternalConstant(ExternalReference::address_of_jslimit(isolate_)),
        MemoryRepresentation::PointerSized());

    IF_NOT (LIKELY(__ StackPointerGreaterThan(limit, kind))) {
      switch (kind) {
        case StackCheckKind::kJSFunctionEntry:
          __ CallRuntime_StackGuardWithGap(isolate_, frame_state,
                                           __ NoContextConstant(),
                                           __ StackCheckOffset());
          break;
        case StackCheckKind::kJSIterationBody:
          __ CallRuntime_HandleNoHeapWritesInterrupts(isolate_, frame_state,
                                                      __ NoContextConstant(),
                                                      __ StackCheckOffset());
          break;
        default:
          __ CallRuntime_StackGuard(isolate_, frame_state,
                                    __ NoContextConstant(),
                                    __ StackCheckOffset());
      }
    }
    END_IF

    return OpIndex::Invalid();
  }

 private:
  Isolate* isolate_ = PipelineData::Get().isolate();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft


#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_
