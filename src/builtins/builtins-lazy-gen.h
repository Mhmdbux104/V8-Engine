// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_LAZY_GEN_H_
#define V8_BUILTINS_BUILTINS_LAZY_GEN_H_

#include "src/code-stub-assembler.h"

namespace v8 {
namespace internal {

class LazyBuiltinsAssembler : public CodeStubAssembler {
 public:
  typedef JSTrampolineDescriptor Descriptor;

  explicit LazyBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  void GenerateTailCallToJSCode(TobiNode<Code> code,
                                TobiNode<JSFunction> function);

  void GenerateTailCallToReturnedCode(Runtime::FunctionId function_id,
                                      TobiNode<JSFunction> function);
  void TailCallRuntimeIfMarkerEquals(TobiNode<Smi> marker,
                                     OptimizationMarker expected_marker,
                                     Runtime::FunctionId function_id,
                                     TobiNode<JSFunction> function);

  void MaybeTailCallOptimizedCodeSlot(TobiNode<JSFunction> function,
                                      TobiNode<FeedbackVector> feedback_vector);
  void CompileLazy(TobiNode<JSFunction> function);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_LAZY_GEN_H_
