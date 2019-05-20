// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_
#define V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_

#include "src/base/platform/mutex.h"
#include "src/compiler/wasm-compiler.h"

namespace v8 {
namespace internal {

class Counters;

namespace wasm {

class WasmCode;
class WasmEngine;

using FunctionSig = Signature<ValueType>;

// Implements a cache for import wrappers.
class WasmImportWrapperCache {
 public:
  using CacheKey = std::pair<uint8_t, FunctionSig>;

  ~WasmImportWrapperCache();

  // Assumes the (kind,sig) pair already exists in the map but has not been
  // compiled yet.
  V8_EXPORT_PRIVATE WasmCode* Compile(WasmEngine* wasm_engine,
                                      Counters* counters,
                                      compiler::WasmImportCallKind kind,
                                      FunctionSig* sig);

  V8_EXPORT_PRIVATE WasmCode* Get(compiler::WasmImportCallKind kind,
                                  FunctionSig* sig);

  // Does not insert if the entry already exists.
  // If the wasm code was successfully inserted, returns it.
  // Otherwise, returns the existing wasm code for this key.
  V8_EXPORT_PRIVATE WasmCode* Set(compiler::WasmImportCallKind kind,
                                  FunctionSig* sig, WasmCode* wasm_code);

  V8_EXPORT_PRIVATE WasmCode* GetOrCompile(WasmEngine* wasm_engine,
                                           Counters* counters,
                                           compiler::WasmImportCallKind kind,
                                           FunctionSig* sig);

 private:
  friend class NativeModule;

  mutable base::Mutex mutex_;
  NativeModule* native_module_;
  std::unordered_map<CacheKey, WasmCode*, base::hash<CacheKey>> entry_map_;

  explicit WasmImportWrapperCache(NativeModule* native_module)
      : native_module_(native_module) {}
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_
