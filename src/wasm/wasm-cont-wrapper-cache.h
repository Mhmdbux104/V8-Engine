// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_CONT_WRAPPER_CACHE_H_
#define V8_WASM_WASM_CONT_WRAPPER_CACHE_H_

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
class WasmContWrapperHandle;

// Implements a cache for import wrappers.
class WasmContWrapperCache {
 public:
  enum class FragmentKind { kNewContWrapper, kContBindFragment };
  struct CacheKey {
    CacheKey(FragmentKind kind, CanonicalTypeIndex type_index)
        : kind(kind), type_index(type_index) {}

    bool operator==(const CacheKey& rhs) const = default;

    FragmentKind kind;
    CanonicalTypeIndex type_index;
  };

  class CacheKeyHash {
   public:
    size_t operator()(const CacheKey& key) const {
      return base::hash_combine(static_cast<uint8_t>(key.kind),
                                key.type_index.index);
    }
  };

  // Helper class to modify the cache under a lock.
  class V8_NODISCARD ModificationScope {
   public:
    explicit ModificationScope(WasmContWrapperCache* cache)
        : cache_(cache), guard_(&cache->mutex_) {}

    WasmCode* AddWrapper(
        WasmCompilationResult result, WasmCode::Kind kind,
        uint64_t signature_hash,
        std::shared_ptr<wasm::WasmContWrapperHandle> wrapper_handle);

   private:
    WasmContWrapperCache* const cache_;
    base::MutexGuard guard_;
  };

  WasmContWrapperCache() = default;
  ~WasmContWrapperCache() = default;

  void LazyInitialize(Isolate* triggering_isolate);

  void Free(std::vector<WasmCode*>& wrappers);

  V8_EXPORT_PRIVATE std::shared_ptr<WasmContWrapperHandle> Get(
      Isolate* isolate, FragmentKind kind, CanonicalTypeIndex type_index);

  V8_EXPORT_PRIVATE
  std::shared_ptr<WasmContWrapperHandle> GetCompiled(
      Isolate* isolate, FragmentKind kind, CanonicalTypeIndex type_index);

  WasmCode* Lookup(Address pc) const;

  void LogForIsolate(Isolate* isolate);

  size_t EstimateCurrentMemoryConsumption() const;

  V8_EXPORT_PRIVATE bool HasCodeForTesting(FragmentKind kind,
                                           CanonicalTypeIndex type_index);

#ifdef DEBUG
  V8_EXPORT_PRIVATE bool IsCompiledWrapper(WasmCodePointer code_pointer);
#endif

 private:
  std::optional<Builtin> BuiltinForWrapper(FragmentKind kind,
                                           const wasm::CanonicalSig* sig);

  std::shared_ptr<WasmContWrapperHandle> CompileWrapper(
      Isolate* isolate, const CacheKey& cache_key,
      const wasm::CanonicalSig* sig,
      std::shared_ptr<WasmContWrapperHandle> optional_handle);

  std::unique_ptr<WasmCodeAllocator> code_allocator_;
  mutable base::Mutex mutex_;
  std::unordered_map<CacheKey, std::weak_ptr<WasmContWrapperHandle>,
                     CacheKeyHash>
      entry_map_;

  // Lookup support. The map key is the instruction start address.
  std::map<Address, WasmCode*> codes_;

  friend class WasmContWrapperHandle;
};

class WasmContWrapperHandle {
 public:
  WasmContWrapperHandle(Address addr, uint64_t signature_hash);
  WasmContWrapperHandle(WasmCode* code, Address addr, uint64_t signature_hash);
  WasmContWrapperHandle(const WasmContWrapperHandle&) = delete;
  WasmContWrapperHandle& operator=(const WasmContWrapperHandle&) = delete;

  ~WasmContWrapperHandle();

  WasmCodePointer code_pointer() const { return code_pointer_; }
  const WasmCode& code() const {
    return *code_.load(std::memory_order_relaxed);
  }
  bool has_code() const {
    return code_.load(std::memory_order_relaxed) != nullptr;
  }

 private:
  void set_code(WasmCode* code);

  const WasmCodePointer code_pointer_;
  std::atomic<WasmCode*> code_ = nullptr;

  friend class WasmContWrapperCache::ModificationScope;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WASM_CONT_WRAPPER_CACHE_H_
