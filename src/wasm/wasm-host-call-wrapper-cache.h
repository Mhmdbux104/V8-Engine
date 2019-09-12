// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_HOST_CALL_WRAPPER_CACHE_H_
#define V8_WASM_WASM_HOST_CALL_WRAPPER_CACHE_H_

#include "src/compiler/wasm-compiler.h"
#include "src/logging/counters.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-code-manager.h"

namespace v8 {
namespace internal {
namespace wasm {

// Implements a cache for host call wrappers.
class WasmHostCallWrapperCache {
 public:
  WasmCode* GetOrCompile(WasmEngine* wasm_engine, Counters* counters,
                         FunctionSig* sig, Address address) {
    base::MutexGuard lock(&mutex_);
    CacheKey key(address, *sig);
    WasmCode*& cached = entry_map_[key];
    if (cached == nullptr) {
      WasmCodeRefScope code_ref_scope;
      // TODO(wasm): no need to hold the lock while compiling a host call.
      cached = compiler::CompileWasmHostCallWrapper(wasm_engine, native_module_,
                                                    sig, address);
      cached->IncRef();
      counters->wasm_generated_code_size()->Increment(
          cached->instructions().length());
      counters->wasm_reloc_size()->Increment(cached->reloc_info().length());
    }
    return cached;
  }

 private:
  friend class NativeModule;
  mutable base::Mutex mutex_;
  NativeModule* native_module_;
  using CacheKey = std::pair<Address, FunctionSig>;
  std::unordered_map<CacheKey, WasmCode*, base::hash<CacheKey>> entry_map_;

  explicit WasmHostCallWrapperCache(NativeModule* native_module)
      : native_module_(native_module) {}
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_HOST_CALL_WRAPPER_CACHE_H_
