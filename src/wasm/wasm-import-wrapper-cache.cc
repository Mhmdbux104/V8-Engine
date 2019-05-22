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
  for (auto& e : entry_map_) {
    if (e.second) {
      ptrs.push_back(e.second);
    }
  }
  WasmCode::DecrementRefCount(VectorOf(ptrs));
}

WasmCode* WasmImportWrapperCache::Get(compiler::WasmImportCallKind kind,
                                      FunctionSig* sig) {
  CacheKey key(static_cast<uint8_t>(kind), *sig);
  return entry_map_[key];
}

void WasmImportWrapperCache::Set(compiler::WasmImportCallKind kind,
                                 FunctionSig* sig, WasmCode* wasm_code) {
  CacheKey key(static_cast<uint8_t>(kind), *sig);
  entry_map_[key] = wasm_code;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
