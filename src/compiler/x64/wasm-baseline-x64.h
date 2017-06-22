// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_WASM_BASELINE_X64_H_
#define V8_COMPILER_WASM_BASELINE_X64_H_

#include <memory>

// Clients of this interface shouldn't depend on lots of compiler internals.
// Do not include anything from src/compiler here!
#include "src/frames.h"
#include "src/macro-assembler.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace compiler {

class WasmBaselinePlatformSpecificData {
 private:
  friend class WasmBaselineCompiler;

  static constexpr RegList kCacheRegs = 1 << 0 |  // rax
                                        1 << 1 |  // rcx
                                        1 << 2 |  // rdx
                                        1 << 3 |  // rbx
                                        1 << 6 |  // rsi
                                        1 << 7;   // rdi

};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_WASM_BASELINE_X64_H_
