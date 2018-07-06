// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_CALL_GEN_H_
#define V8_BUILTINS_BUILTINS_CALL_GEN_H_

#include "src/code-stub-assembler.h"

namespace v8 {
namespace internal {

class CallOrConstructBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit CallOrConstructBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  void CallOrConstructWithArrayLike(TobiNode<Object> target,
                                    SloppyTobiNode<Object> new_target,
                                    TobiNode<Object> arguments_list,
                                    TobiNode<Context> context);
  void CallOrConstructDoubleVarargs(TobiNode<Object> target,
                                    SloppyTobiNode<Object> new_target,
                                    TobiNode<FixedDoubleArray> elements,
                                    TobiNode<Int32T> length,
                                    TobiNode<Int32T> args_count,
                                    TobiNode<Context> context,
                                    TobiNode<Int32T> kind);
  void CallOrConstructWithSpread(TobiNode<Object> target,
                                 TobiNode<Object> new_target,
                                 TobiNode<Object> spread,
                                 TobiNode<Int32T> args_count,
                                 TobiNode<Context> context);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_CALL_GEN_H_
