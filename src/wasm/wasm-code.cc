// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-code.h"

#include "src/base/macros.h"
#include "src/codegen.h"
#include "src/disassembler.h"
#include "src/globals.h"
#include "src/heap/spaces.h"
#include "src/objects-inl.h"
#include "src/wasm/wasm-objects.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

WasmHeap WasmHeap::instance_;

WasmCode* WasmHeap::NewWasmCode(const CodeDesc& desc) {
  DCHECK_NULL(desc.unwinding_info);

  size_t code_size = desc.instr_size;
  Address code_start = code_range_->AllocateWasmMemory(code_size);
  return WasmCode::Create({code_start, code_size}, desc);
}

WasmCode* WasmHeap::CloneFromCodeObject(Handle<Code> code) {
  DisallowHeapAllocation no_gc;
  Address code_start =
      code_range_->AllocateWasmMemory(code->instruction_size());
  memcpy(code_start, code->instruction_start(), code->instruction_size());
  std::unique_ptr<byte[]> reloc_info;
  if (code->relocation_size()) {
    reloc_info = std::make_unique<byte[]>(code->relocation_size());
    memcpy(reloc_info.get(), code->relocation_start(), code->relocation_size());
  }
  WasmCode* ret =
      new WasmCode(code_start, code->instruction_size(), std::move(reloc_info),
                   code->relocation_size(),
                   Builtins::kWasmCompileLazy == code->builtin_index());
  intptr_t delta = code_start - code->instruction_start();
  for (RelocIterator it(*ret, RelocInfo::kApplyMask); !it.done(); it.next()) {
    it.rinfo()->apply(delta);
  }
  Assembler::FlushICache(code->GetIsolate(), ret->instructions().start(),
                         ret->instructions().size());
  return ret;
}

WasmCode* WasmHeap::CopyCode(const WasmCode* original) {
  Address code_start =
      code_range_->AllocateWasmMemory(original->instructions().size());
  std::unique_ptr<byte[]> reloc_info;
  if (original->reloc_info().size()) {
    reloc_info = std::make_unique<byte[]>(original->reloc_info().size());
    memcpy(reloc_info.get(), original->reloc_info().start(),
           original->reloc_info().size());
  }
  memcpy(code_start, original->instructions().start(),
         original->instructions().size());
  WasmCode* ret =
      new WasmCode(code_start, original->instructions().size(),
                   std::move(reloc_info), original->reloc_info().size());

  intptr_t delta = code_start - original->instructions().start();
  for (RelocIterator it(*ret, RelocInfo::kApplyMask); !it.done(); it.next()) {
    it.rinfo()->apply(delta);
  }

  ret->source_positions = original->source_positions;
  ret->index = original->index;

  return ret;
}

void WasmHeap::RegisterDeoptData(SpecializationData* data, uint32_t fct_index) {
  const WasmCode* code = data->code_table[fct_index];
  RegisterDeoptData(data, code, fct_index);
}

void WasmHeap::RegisterDeoptData(SpecializationData* data, const WasmCode* code,
                                 uint32_t fct_index) {
  DCHECK_EQ(code->index, fct_index);
  DCHECK_NOT_NULL(code);
  Address start = code->instructions().start();
  deopt_lookup_.insert(std::make_pair(start, std::make_pair(data, code)));
}

std::pair<SpecializationData*, const WasmCode*> WasmHeap::GetDeoptData(
    Address pc) {
  if (deopt_lookup_.empty()) return {nullptr, nullptr};

  auto iter = deopt_lookup_.upper_bound(pc);
  if (iter == deopt_lookup_.begin()) return {nullptr, nullptr};
  --iter;
  const WasmCode* code = iter->second.second;
  Address start = iter->first;
  DCHECK_EQ(start, code->instructions().start());
  if (pc >= code->instructions().start() && pc < code->instructions().end()) {
    return iter->second;
  }
  return {nullptr, nullptr};
}

WasmCode* WasmCode::Create(Vector<byte> executable_buffer,
                           const CodeDesc& desc) {
  DCHECK_GE(executable_buffer.size(), desc.instr_size);
  memcpy(executable_buffer.start(), desc.buffer, desc.instr_size);
  std::unique_ptr<byte[]> reloc_info;
  if (desc.reloc_size) {
    reloc_info = std::make_unique<byte[]>(desc.reloc_size);
    memcpy(reloc_info.get(), desc.buffer + desc.buffer_size - desc.reloc_size,
           desc.reloc_size);
  }
  WasmCode* ret = new WasmCode(executable_buffer.start(), desc.instr_size,
                               std::move(reloc_info), desc.reloc_size);

  // TODO(mtrofin): this is a copy and paste from Code::CopyFrom.
  int mode_mask = RelocInfo::kCodeTargetMask |
                  RelocInfo::ModeMask(RelocInfo::EMBEDDED_OBJECT) |
                  RelocInfo::ModeMask(RelocInfo::RUNTIME_ENTRY) |
                  RelocInfo::kApplyMask;
  // Needed to find target_object and runtime_entry on X64
  TurboAssembler* origin = reinterpret_cast<TurboAssembler*>(desc.origin);
  AllowDeferredHandleDereference embedding_raw_address;
  for (RelocIterator it(*ret, mode_mask); !it.done(); it.next()) {
    RelocInfo::Mode mode = it.rinfo()->rmode();
    if (mode == RelocInfo::EMBEDDED_OBJECT) {
      Handle<HeapObject> p = it.rinfo()->target_object_handle(origin);
      it.rinfo()->set_target_object(*p, SKIP_WRITE_BARRIER);
    } else if (RelocInfo::IsCodeTarget(mode)) {
      // rewrite code handles to direct pointers to the first instruction in the
      // code object
      Handle<Object> p = it.rinfo()->target_object_handle(origin);
      Code* code = Code::cast(*p);
      it.rinfo()->set_target_address(
          origin->isolate(), code->instruction_start(), SKIP_WRITE_BARRIER);
    } else if (RelocInfo::IsRuntimeEntry(mode)) {
      Address p = it.rinfo()->target_runtime_entry(origin);
      it.rinfo()->set_target_runtime_entry(origin->isolate(), p,
                                           SKIP_WRITE_BARRIER);
    } else {
      intptr_t delta = ret->instructions().start() - desc.buffer;
      it.rinfo()->apply(delta);
    }
  }
  // We'll flush anyway at instantiation.

  return ret;
}

void WasmCode::Print(Isolate* isolate) {
  OFStream os(stdout);
  Disassembler::Decode(isolate, &os, instructions().start(),
                       instructions().end(), nullptr);
}
