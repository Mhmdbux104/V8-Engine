// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_CODE_H_
#define V8_WASM_CODE_H_

#include "src/objects.h"
#include "src/vector.h"

#include <map>

namespace v8 {
namespace internal {

struct CodeDesc;
class CodeRange;
struct SpecializationData;
class WasmCompiledModule;

namespace wasm {

typedef Address GlobalHandleAddress;

class WasmCode final {
 public:
  static WasmCode Create(Vector<byte> executable_buffer, const CodeDesc& desc);
  // Make another WasmCode that references the same addresses as original.
  // This is for lazy compile, where we want to link with the lazy compile
  // builtin.
  static WasmCode CreateShallowCopy(const WasmCode& other);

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
  bool is_null() const { return instruction_buffer_size_ == 0; }

  // TODO(mtrofin): move this away
  GlobalHandleAddress source_positions = nullptr;
  bool is_lazy_builtin() const { return is_lazy_builtin_; }

  // TODO(mtrofin): make these part of construction
  uint32_t index = 0;
  int32_t trap_handler_index = -1;

  void Print(Isolate* isolate);

 private:
  friend class WasmHeap;

  WasmCode(Address instr_start, size_t instr_size,
           std::unique_ptr<const byte[]>&& reloc_info, size_t reloc_info_size,
           bool is_lazy_builtin = false)
      : instruction_start_(instr_start),
        instruction_buffer_size_(instr_size),
        reloc_info_(std::move(reloc_info)),
        reloc_info_size_(reloc_info_size),
        is_lazy_builtin_(is_lazy_builtin) {
    DCHECK(reloc_info_size == 0 || reloc_info_);
  }

  Address instruction_start_ = nullptr;
  size_t instruction_buffer_size_ = 0;
  std::unique_ptr<const byte[]> reloc_info_;
  size_t reloc_info_size_ = 0;
  bool is_lazy_builtin_ = false;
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

  void RegisterDeoptData(SpecializationData* data, uint32_t fct_index);
  std::pair<SpecializationData*, uint32_t> GetDeoptData(Address pc);

 private:
  static WasmHeap instance_;

  // TODO(mtrofin): replace with a sorted vector; also, this will be broken into
  // a pc->module memory, and then in there pc->function id.
  std::map<Address, std::pair<SpecializationData*, uint32_t>> deopt_lookup_;
  void InternalInit(CodeRange* range) { instance_.code_range_ = range; }
  CodeRange* code_range_ = nullptr;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif
