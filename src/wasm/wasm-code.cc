// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-code.h"

#include "src/base/macros.h"
#include "src/objects-inl.h"
#include "src/globals.h"
#include "src/heap/spaces.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

WasmHeap WasmHeap::instance_;

WasmCode WasmHeap::NewWasmCode(const CodeDesc& desc, int prologue_offset) {
  DCHECK_NULL(desc.unwinding_info);

  size_t code_size = desc.instr_size;
  Address code_start = code_range_->AllocateWasmMemory(code_size);

  return WasmCode::Create({code_start, code_size}, desc);
}

WasmCode WasmHeap::CloneFromCodeObject(Handle<Code> code) {
  DisallowHeapAllocation no_gc;
  Address code_start = code_range_->AllocateWasmMemory(code->instruction_size());
  memcpy(code_start, code->instruction_start(), code->instruction_size());
  std::unique_ptr<byte[]> reloc_info = std::make_unique<byte[]>(code->relocation_size());
  memcpy(reloc_info.get(), code->relocation_start(), code->relocation_size());
  WasmCode ret(code_start, code->instruction_size(), std::move(reloc_info), code->relocation_size());
  return ret;
}

WasmCode WasmHeap::CopyCode(const WasmCode& original) {
  Address code_start = code_range_->AllocateWasmMemory(original.instructions().size());
  std::unique_ptr<byte[]> reloc_info = std::make_unique<byte[]>(original.reloc_info().size());
  memcpy(code_start, original.instructions().start(), original.instructions().size());
  memcpy(reloc_info.get(), original.reloc_info().start(), original.reloc_info().size());
  WasmCode ret(code_start, original.instructions().size(), std::move(reloc_info), original.reloc_info().size());
  return ret;
}

WasmCode::WasmCode(WasmCode&& original) {
  instruction_start_ = original.instruction_start_;
  instruction_buffer_size_ = original.instruction_buffer_size_;
  reloc_info_ = std::move(original.reloc_info_);
  reloc_info_size_ = original.reloc_info_size_;
  source_positions = original.source_positions;
  index = original.index;
  trap_handler_index = original.trap_handler_index;

  original.instruction_start_ = nullptr;
  original.instruction_buffer_size_ = 0;
  original.reloc_info_size_ = 0;
  DCHECK(!original.reloc_info_);

  original.source_positions = nullptr;
  original.index = 0;
  original.trap_handler_index = -1;
}

WasmCode WasmCode::Create(Vector<byte> executable_buffer, const CodeDesc& desc) {
  DCHECK_GE(executable_buffer.size(), desc.instr_size);
  memcpy(executable_buffer.start(), desc.buffer, desc.instr_size);
  std::unique_ptr<byte[]> reloc_info = std::make_unique<byte[]>(desc.reloc_size);
  memcpy(reloc_info.get(), desc.buffer + desc.buffer_size - desc.reloc_size, desc.reloc_size);
  WasmCode ret(executable_buffer.start(),
               desc.instr_size,
               std::move(reloc_info),
               desc.reloc_size);
  return ret;
}
