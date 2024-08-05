// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_DECORATORS_GEN_H_
#define V8_BUILTINS_BUILTINS_DECORATORS_GEN_H_

#include "src/codegen/code-stub-assembler.h"

namespace v8 {
namespace internal {

class DecoratorsBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit DecoratorsBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_DECORATORS_GEN_H_