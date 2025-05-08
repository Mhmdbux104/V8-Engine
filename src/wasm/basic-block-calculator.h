// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_BASIC_BLOCK_CALCULATOR_H_
#define V8_WASM_BASIC_BLOCK_CALCULATOR_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/wasm/function-body-decoder.h"
#include "src/wasm/wasm-code-coverage.h"

namespace v8::internal::wasm {
class BasicBlockCalculator {
 public:
  BasicBlockCalculator(Zone* zone, const FunctionBody& func_body)
      : zone_(zone), start_(func_body.start), end_(func_body.end) {}

  void V8_EXPORT_PRIVATE ComputeBasicBlocks();
  std::vector<WasmCodeRange>& GetCodeRanges() { return basic_block_ranges_; }

  struct Control {
    bool IsTryBlock() const {
      return opcode == kExprTry || opcode == kExprTryTable;
    }

    WasmOpcode opcode;
    bool unreachable;
  };

 private:
  void StartNewBlock(Decoder* decoder);
  void EndCurrentBlock(Decoder* decoder);

  void PushControl(WasmOpcode opcode) {
    bool unreachable = false;
    if (!control_.empty()) {
      unreachable = current_control().unreachable;
    }
    control_.push_back({opcode, unreachable});
  }
  void PopControl() {
    DCHECK(!control_.empty());
    control_.pop_back();
  }
  Control& current_control() {
    DCHECK(!control_.empty());
    return control_.back();
  }

  Zone* zone_;
  const uint8_t* start_;
  const uint8_t* end_;
  std::vector<Control> control_;

  int current_basic_block_ = -1;
  uint32_t current_basic_block_start_pos_ = 0;
  bool at_block_end_ = false;
  std::vector<WasmCodeRange> basic_block_ranges_;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_BASIC_BLOCK_CALCULATOR_H_
