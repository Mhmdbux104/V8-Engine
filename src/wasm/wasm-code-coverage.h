// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_CODE_COVERAGE_H_
#define V8_WASM_WASM_CODE_COVERAGE_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include <vector>

#include "src/base/vector.h"

namespace v8 {
namespace internal {
namespace wasm {

struct WasmCodeRange {
  WasmCodeRange() : WasmCodeRange(kNoCodePosition, kNoCodePosition) {}
  WasmCodeRange(int start, int end) : start(start), end(end) {}

  bool operator==(const WasmCodeRange& rhs) const {
    return (start == rhs.start) && (end == rhs.end);
  }

  int32_t start, end;

 private:
  static constexpr int kNoCodePosition = -1;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8
//
#endif  // V8_WASM_WASM_CODE_COVERAGE_H_
