// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_CODE_H_
#define V8_WASM_CODE_H_

#include "src/objects.h"
#include "src/vector.h"

namespace v8 {
namespace internal {

struct CodeDesc;
class CodeRange;

namespace wasm {

typedef Address GlobalHandleAddress;

class WasmCode final {
 public:
  static WasmCode Create(Vector<byte> executable_buffer, const CodeDesc& desc);
  static WasmCode FromBuiltin(Handle<Code> builtin);

  WasmCode() {}
  WasmCode(WasmCode&&) = default;
  WasmCode(const WasmCode&) = delete;

  WasmCode& operator=(WasmCode&& src) = default;
  WasmCode& operator=(const WasmCode& src) = delete;

  Vector<byte> instructions() const {
    return {instruction_start_, instruction_buffer_size_};
  }
  Vector<const byte> reloc_info() const {
    return {reloc_info_.get(), reloc_info_size_};
  }
  bool is_null() const {
    DCHECK_EQ(instruction_start_ == nullptr, instruction_buffer_size_ == 0);
    DCHECK_EQ(instruction_start_ == nullptr, reloc_info_ == nullptr);
    return instruction_buffer_size_ == 0;
  }

  // TODO(mtrofin): move this away
  GlobalHandleAddress source_positions = nullptr;

  // TODO(mtrofin): make these part of construction
  uint32_t index = 0;
  int32_t trap_handler_index = -1;

  void Print(Isolate* isolate);

 private:
  friend class WasmHeap;

  WasmCode(Address instr_start, size_t instr_size,
           std::unique_ptr<const byte[]>&& reloc_info, size_t reloc_info_size)
      : instruction_start_(instr_start),
        instruction_buffer_size_(instr_size),
        reloc_info_(std::move(reloc_info)),
        reloc_info_size_(reloc_info_size) {}

  Address instruction_start_ = nullptr;
  size_t instruction_buffer_size_ = 0;
  std::unique_ptr<const byte[]> reloc_info_;
  size_t reloc_info_size_ = 0;
};

struct WasmDeoptData {
  uint32_t index;
  GlobalHandleAddress weak_instance;
};

class WasmHeap final {
 public:
  static void Init(CodeRange* range) { instance_.InternalInit(range); }
  static WasmHeap* Instance() { return &instance_; }

  WasmCode NewWasmCode(const CodeDesc& desc, int prologue_offset);
  WasmCode CopyCode(const WasmCode& orig);

  // TODO(mtrofin): Remove. This is here just because wasm-to-js wrappers
  // are compiled through a different pipeline, which doesn't yet
  // produce WasmCode.
  WasmCode CloneFromCodeObject(Handle<Code> code);

  void RegisterDeoptData(const WasmCode& code, WasmDeoptData data);
  WasmDeoptData GetDeoptData(Address pc);

 private:
  static WasmHeap instance_;

  void InternalInit(CodeRange* range) { instance_.code_range_ = range; }
  CodeRange* code_range_ = nullptr;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif
