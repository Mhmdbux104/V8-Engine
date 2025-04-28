// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_
#define V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include <unordered_map>

#include "src/base/platform/mutex.h"
#include "src/wasm/module-instantiate.h"
#include "src/wasm/wasm-code-manager.h"

namespace v8::internal::wasm {

class WasmCode;
class WasmEngine;
class WasmWrapperCodePointer;

// Implements a cache for import wrappers.
class WasmImportWrapperCache {
 public:
  struct CacheKey {
    CacheKey(ImportCallKind kind, CanonicalTypeIndex type_index,
             int expected_arity, Suspend suspend)
        : kind(kind),
          type_index(type_index),
          expected_arity(expected_arity),
          suspend(suspend) {}

    bool operator==(const CacheKey& rhs) const = default;

    ImportCallKind kind;
    CanonicalTypeIndex type_index;
    int expected_arity;
    Suspend suspend;
  };

  class CacheKeyHash {
   public:
    size_t operator()(const CacheKey& key) const {
      return base::hash_combine(static_cast<uint8_t>(key.kind),
                                key.type_index.index, key.expected_arity);
    }
  };

  struct CacheKeyWithIsolate : public CacheKey {
    CacheKeyWithIsolate(Isolate* isolate, ImportCallKind kind,
                        CanonicalTypeIndex type_index, int expected_arity,
                        Suspend suspend)
        : CacheKey(kind, type_index, expected_arity, suspend),
          isolate(isolate) {}

    bool operator==(const CacheKeyWithIsolate& rhs) const = default;

    Isolate* isolate;
  };

  class CacheKeyWithIsolateHash {
   public:
    size_t operator()(const CacheKeyWithIsolate& key) const {
      return base::hash_combine(static_cast<uint8_t>(key.kind),
                                key.type_index.index, key.expected_arity,
                                key.isolate);
      // return base::hash_combine(static_cast<CacheKey>(key),
      // reinterpret_cast<intptr_t>());
    }
  };

  // Helper class to modify the cache under a lock.
  class V8_NODISCARD ModificationScope {
   public:
    explicit ModificationScope(WasmImportWrapperCache* cache)
        : cache_(cache), guard_(&cache->mutex_) {}

    // V8_EXPORT_PRIVATE WasmCode* operator[](const CacheKey& key);

    WasmCode* AddWrapper(const CacheKey& key, WasmCompilationResult result,
                         WasmCode::Kind kind, uint64_t signature_hash);

   private:
    WasmImportWrapperCache* const cache_;
    base::MutexGuard guard_;
  };

  WasmImportWrapperCache() = default;
  ~WasmImportWrapperCache() = default;

  void LazyInitialize(Isolate* triggering_isolate);

  void Free(std::vector<WasmCode*>& wrappers);

  V8_EXPORT_PRIVATE std::shared_ptr<WasmWrapperCodePointer> Get(
      Isolate* isolate, ImportCallKind kind, CanonicalTypeIndex type_index,
      int expected_arity, Suspend suspend, const wasm::CanonicalSig* sig);

  V8_EXPORT_PRIVATE
  std::shared_ptr<WasmWrapperCodePointer> GetCompiled(
      Isolate* isolate, ImportCallKind kind, CanonicalTypeIndex type_index,
      int expected_arity, Suspend suspend, const wasm::CanonicalSig* sig,
      bool source_positions);

  V8_EXPORT_PRIVATE
  std::shared_ptr<WasmWrapperCodePointer> CompileWasmJsFastCallWrapper(
      DirectHandle<JSReceiver> js_receiver, const wasm::CanonicalSig* sig);

  WasmCode* Lookup(Address pc) const;

  void LogForIsolate(Isolate* isolate);

  size_t EstimateCurrentMemoryConsumption() const;

 private:
  std::unique_ptr<WasmCodeAllocator> code_allocator_;
  mutable base::Mutex mutex_;
  std::unordered_map<CacheKeyWithIsolate, std::weak_ptr<WasmWrapperCodePointer>,
                     CacheKeyWithIsolateHash>
      code_pointer_map_;
  std::vector<std::weak_ptr<WasmWrapperCodePointer>> non_shared_code_pointers_;

  // Lookup support. The map key is the instruction start address.
  std::map<Address, WasmCode*> codes_;

  friend class WasmWrapperCodePointer;
};

class WasmWrapperCodePointer {
 public:
  // TODO(sroettger): make the constructor private and make the Cache a friend.
  WasmWrapperCodePointer(Address addr, uint64_t signature_hash);
  ~WasmWrapperCodePointer();

  WasmCodePointer code_pointer() const { return code_pointer_; }
  const WasmCode& code() const { return *code_.load(); }
  bool has_code() const { return code_.load() != nullptr; }

  [[nodiscard]] WasmCode* ReleaseCode() { return code_.exchange(nullptr); }

 private:
  void set_code(WasmCode* code);

  const WasmCodePointer code_pointer_;
  // TODO(sroettger): Does this need to be atomic? It will only get written to
  // while the WasmImportWrapperCache mutex is held.
  std::atomic<WasmCode*> code_ = nullptr;

  friend class WasmImportWrapperCache;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WASM_IMPORT_WRAPPER_CACHE_H_
