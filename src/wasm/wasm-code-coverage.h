// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_CODE_COVERAGE_H_
#define V8_WASM_WASM_CODE_COVERAGE_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include <stddef.h>

namespace v8::internal::wasm {

// Represents a range of code byte offsets in the form [start, end], inclusive
// at both ends.
// Offsets are calculated from the start of the function wire bytes, not from
// the start of the module.
struct WasmCodeRange {
  constexpr WasmCodeRange() = default;
  constexpr WasmCodeRange(int start, int end) : start(start), end(end) {}

  constexpr bool operator==(const WasmCodeRange& rhs) const = default;

  int start = kNoCodePosition;
  int end = kNoCodePosition;

 private:
  static constexpr int kNoCodePosition = -1;
};

class WasmFunctionCoverageData {
 public:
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

  void SetCodeRanges(base::Vector<const WasmCodeRange> code_ranges) {
    DCHECK(counts_.empty() && code_ranges_.empty());
    counts_ = base::OwnedVector<uint32_t>::New(code_ranges.size());
    code_ranges_ = base::OwnedCopyOf(code_ranges);
  }
  const base::Vector<const WasmCodeRange> GetCodeRanges() const {
    return base::Vector<const WasmCodeRange>(code_ranges_.data(),
                                             code_ranges_.size());
  }
  uint32_t* GetCountsBuffer() { return counts_.data(); }

 private:
  base::OwnedVector<const WasmCodeRange> code_ranges_;
  base::OwnedVector<uint32_t> counts_;
};

class WasmModuleCoverageData {
 public:
  explicit WasmModuleCoverageData(uint32_t function_count) {
    function_data_ =
        base::OwnedVector<std::unique_ptr<WasmFunctionCoverageData>>::New(
            function_count);
  }

  WasmFunctionCoverageData* InstallCoverageData(
      int function_index, base::Vector<const WasmCodeRange> code_ranges) {
    function_data_[function_index] =
        std::make_unique<WasmFunctionCoverageData>();
    function_data_[function_index]->SetCodeRanges(code_ranges);
    return function_data_[function_index].get();
  }

  size_t GetFunctionCount() const { return function_data_.size(); }

  WasmFunctionCoverageData* GetFunctionCoverageData(
      size_t function_index) const {
    DCHECK_LT(function_index, GetFunctionCount());
    return function_data_[function_index].get();
  }

 private:
  base::OwnedVector<std::unique_ptr<WasmFunctionCoverageData>> function_data_;
};

}  // namespace v8::internal::wasm
#endif  // V8_WASM_WASM_CODE_COVERAGE_H_
