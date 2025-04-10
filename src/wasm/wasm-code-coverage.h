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

class WasmFunctionCoverageData {
 public:
  explicit WasmFunctionCoverageData(
      const std::vector<WasmCodeRange>& code_ranges);

  size_t SlotCount() const { return counts_.size(); }
  uint32_t StartPosition(size_t index) const {
    DCHECK_LT(index, SlotCount());
    return code_ranges_[index].start;
  }
  uint32_t EndPosition(size_t index) const {
    DCHECK_LT(index, SlotCount());
    return code_ranges_[index].end;
  }
  uint32_t HitCount(size_t index) const {
    DCHECK_LT(index, SlotCount());
    return counts_[index];
  }

  const std::vector<WasmCodeRange>& GetCodeRanges() const {
    return code_ranges_;
  }
  uint32_t* GetCountsBuffer() { return counts_.data(); }

 private:
  std::vector<WasmCodeRange> code_ranges_;
  std::vector<uint32_t> counts_;
};

class WasmModuleCoverageData {
 public:
  explicit WasmModuleCoverageData(uint32_t function_count) {
    function_data_.resize(function_count);
  }

  uint32_t* InstallCoverageData(int function_index,
                                const std::vector<WasmCodeRange>& code_ranges) {
    function_data_[function_index] =
        std::make_unique<WasmFunctionCoverageData>(code_ranges);
    return function_data_[function_index].get()->GetCountsBuffer();
  }

  size_t GetFunctionCount() const { return function_data_.size(); }

  WasmFunctionCoverageData* GetFunctionCoverageData(
      size_t function_index) const {
    DCHECK_LT(function_index, GetFunctionCount());
    return function_data_[function_index].get();
  }

 private:
  std::vector<std::unique_ptr<WasmFunctionCoverageData>> function_data_;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8
//
#endif  // V8_WASM_WASM_CODE_COVERAGE_H_
