// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_DEOPT_DATA_H_
#define V8_WASM_WASM_DEOPT_DATA_H_
#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

// TODO: We probably don't want to include this...
#include "src/compiler/backend/code-generator.h"
#include "src/execution/isolate.h"
#include "src/objects/deoptimization-data-inl.h"
#include "src/objects/deoptimization-data.h"
#include "src/utils/utils.h"

namespace v8::internal::wasm {

struct WasmDeoptData {
  uint32_t entry_count = 0;
  uint32_t translation_array_size = 0;
  uint32_t deopt_literals_size = 0;
  int deopt_exit_start_offset = 0;
  int eager_deopt_count = 0;
};

struct WasmDeoptEntry {
  BytecodeOffset bytecode_offset = BytecodeOffset::None();
  int translation_index = -1;
  int pc_offset = -1;
};

class WasmDeoptView {
 public:
  explicit WasmDeoptView(base::Vector<const uint8_t> deopt_data)
      : deopt_data_(deopt_data) {
    if (!deopt_data.empty()) {
      static_assert(std::is_trivially_copy_assignable_v<WasmDeoptData>);
      DCHECK_GE(deopt_data_.size(), sizeof(WasmDeoptData));
      std::memcpy(&base_data_, deopt_data_.begin(), sizeof base_data_);
    }
  }

  bool HasDeoptData() const { return !deopt_data_.empty(); }

  const WasmDeoptData& GetDeoptData() const {
    DCHECK(HasDeoptData());
    return base_data_;
  }

  base::Vector<const uint8_t> GetTranslationsArray() const {
    DCHECK(HasDeoptData());
    return {deopt_data_.begin() + sizeof base_data_,
            base_data_.translation_array_size};
  }

  WasmDeoptEntry GetDeoptEntry(uint32_t deopt_index) const {
    DCHECK(HasDeoptData());
    DCHECK(deopt_index < base_data_.entry_count);
    WasmDeoptEntry result;
    const uint8_t* begin = deopt_data_.begin() + sizeof base_data_ +
                           base_data_.translation_array_size;
    std::memcpy(&result, begin, sizeof result);
    return result;
  }

  std::vector<compiler::DeoptimizationLiteral> BuildDeoptimizationLiteralArray(
      Isolate* isolate) {
    DCHECK(HasDeoptData());
    static_assert(
        std::is_trivially_copy_assignable_v<compiler::DeoptimizationLiteral>);
    std::vector<compiler::DeoptimizationLiteral> deopt_literals(
        base_data_.deopt_literals_size);
    const uint8_t* data = deopt_data_.begin() + sizeof base_data_ +
                          base_data_.translation_array_size +
                          sizeof(WasmDeoptEntry) * base_data_.entry_count;
    std::memcpy(deopt_literals.data(), data,
                base_data_.deopt_literals_size * sizeof deopt_literals[0]);
    return deopt_literals;
  }

 private:
  base::Vector<const uint8_t> deopt_data_;
  WasmDeoptData base_data_;
};

}  // namespace v8::internal::wasm
#endif  // V8_WASM_WASM_DEOPT_DATA_H_
