// Copyright 2025 the V8 project authors. All rights reserved.
// Copyright (C) Microsoft Corporation. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-code-coverage.h"

namespace v8 {
namespace internal {
namespace wasm {

WasmFunctionCoverageData::WasmFunctionCoverageData(
    const std::vector<WasmCodeRange>& code_ranges)
    : code_ranges_(code_ranges) {
  counts_.resize(code_ranges.size());
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
