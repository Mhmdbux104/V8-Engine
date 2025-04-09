// Copyright 2025 the V8 project authors. All rights reserved.
// Copyright (C) Microsoft Corporation. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-code-coverage.h"

namespace v8 {
namespace internal {
namespace wasm {

WasmFunctionCoverageData::WasmFunctionCoverageData(
    const base::OwnedVector<WasmCodeRange>& code_ranges) {
  counts_.resize(code_ranges.size());
  src_pos_starts_.reserve(code_ranges.size());
  src_pos_ends_.reserve(code_ranges.size());
  for (size_t i = 0; i < code_ranges.size(); i++) {
    src_pos_starts_.push_back(code_ranges[i].start);
    src_pos_ends_.push_back(code_ranges[i].end);
  }
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
