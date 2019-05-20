// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-import-wrapper-cache.h"

#include <vector>

#include "src/logging/counters.h"
#include "src/wasm/wasm-code-manager.h"

namespace v8 {
namespace internal {
namespace wasm {

WasmImportWrapperCache::~WasmImportWrapperCache() {
  std::vector<WasmCode*> ptrs;
  ptrs.reserve(entry_map_.size());
  for (auto& e : entry_map_) ptrs.push_back(e.second);
  WasmCode::DecrementRefCount(VectorOf(ptrs));
}

WasmCode* WasmImportWrapperCache::Compile(WasmEngine* wasm_engine,
                                          Counters* counters,
                                          compiler::WasmImportCallKind kind,
                                          FunctionSig* sig) {
  CacheKey key(static_cast<uint8_t>(kind), *sig);
  auto it = entry_map_.find(key);
  // Entry should exist, so that we don't insert a new one and invalidate
  // other threads' iterators/references.
  DCHECK(it != entry_map_.end());
  // But it should not have been compiled yet.
  DCHECK_NULL(it->second);
  bool source_positions = native_module_->module()->origin == kAsmJsOrigin;
  // Keep the {WasmCode} alive until we explicitly call {IncRef}.
  WasmCodeRefScope code_ref_scope;
  auto wasm_code = compiler::CompileWasmImportCallWrapper(
      wasm_engine, native_module_, kind, sig, source_positions);
  it->second = wasm_code;
  wasm_code->IncRef();
  counters->wasm_generated_code_size()->Increment(
      wasm_code->instructions().length());
  counters->wasm_reloc_size()->Increment(wasm_code->reloc_info().length());
  return wasm_code;
}

WasmCode* WasmImportWrapperCache::Get(compiler::WasmImportCallKind kind,
                                      FunctionSig* sig) {
  CacheKey key(static_cast<uint8_t>(kind), *sig);
  return entry_map_[key];
}

WasmCode* WasmImportWrapperCache::Set(compiler::WasmImportCallKind kind,
                                      FunctionSig* sig, WasmCode* wasm_code) {
  CacheKey key(static_cast<uint8_t>(kind), *sig);
  return entry_map_.emplace(key, wasm_code).first->second;
}

WasmCode* WasmImportWrapperCache::GetOrCompile(
    WasmEngine* wasm_engine, Counters* counters,
    compiler::WasmImportCallKind kind, FunctionSig* sig) {
  auto wasm_code = Get(kind, sig);
  if (!wasm_code) {
    wasm_code = Compile(wasm_engine, counters, kind, sig);
  }
  return wasm_code;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
