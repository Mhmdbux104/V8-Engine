// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_MEMORY_H_
#define V8_WASM_MEMORY_H_

#include <unordered_map>

#include "src/flags.h"
#include "src/handles.h"
#include "src/objects/js-array.h"

namespace v8 {
namespace internal {
namespace wasm {

class MemoryManager {
 public:
  MemoryManager() {}
  ~MemoryManager();

  // ReserveAddressSpace attempts to increase the allocated address space
  // counter and returns true if the result is less than the address space
  // limit. Otherwise, it returns false and leaves the allocated address space
  // counter unchanged.
  bool ReserveAddressSpace(size_t num_bytes);

  void RegisterAllocation(const void* allocation_base, size_t allocation_length,
                          const void* buffer_start, size_t buffer_length);

  struct AllocationData {
    const void* allocation_base = nullptr;
    size_t const allocation_length = 0;
    const void* buffer_start = nullptr;
    size_t buffer_length = 0;

   private:
    AllocationData(const void* allocation_base, size_t allocation_length,
                   const void* buffer_start, size_t buffer_length)
        : allocation_base(allocation_base),
          allocation_length(allocation_length),
          buffer_start(buffer_start),
          buffer_length(buffer_length) {
      DCHECK_LE(reinterpret_cast<uintptr_t>(allocation_base),
                reinterpret_cast<uintptr_t>(buffer_start));
      DCHECK_GE(
          reinterpret_cast<uintptr_t>(allocation_base) + allocation_length,
          reinterpret_cast<uintptr_t>(buffer_start));
      DCHECK_GE(
          reinterpret_cast<uintptr_t>(allocation_base) + allocation_length,
          reinterpret_cast<uintptr_t>(buffer_start) + buffer_length);
    }

    friend MemoryManager;
  };

  // Decreases the amount of reserved address space
  void ReleaseReservation(size_t num_bytes);

  // Removes an allocation from the tracker
  AllocationData ReleaseAllocation(const void* buffer_start);

  bool IsWasmBuffer(const void* buffer_start) const;

 private:
#if V8_TARGET_ARCH_64_BIT
  static constexpr size_t kAddressSpaceLimit = 0x10000000000L;  // 1 TiB
#else
  // Address space reservations are currently only meaningful for using trap
  // handlers, which is currently only supported on x64. On other platforms, we
  // set the limit to 0 to force always falling back on bounds checks.
  static constexpr size_t kAddressSpaceLimit = 0;
#endif
  size_t reserved_address_space_ = 0;
  size_t allocated_address_space_ = 0;

  // Track Wasm memory allocation information. This is keyed by the start of the
  // buffer, rather than by the start of the allocation.
  std::unordered_map<const void*, AllocationData> allocations_;

  DISALLOW_COPY_AND_ASSIGN(MemoryManager);
};

Handle<JSArrayBuffer> NewArrayBuffer(
    Isolate*, size_t size, bool require_guard_regions,
    SharedFlag shared = SharedFlag::kNotShared);

Handle<JSArrayBuffer> SetupArrayBuffer(
    Isolate*, void* allocation_base, size_t allocation_length,
    void* backing_store, size_t size, bool is_external,
    bool enable_guard_regions, SharedFlag shared = SharedFlag::kNotShared);

void ExternalizeMemoryBuffer(Isolate* isolate, Handle<JSArrayBuffer> buffer,
                             bool free_memory);
void DetachMemoryBuffer(Isolate* isolate, Handle<JSArrayBuffer> buffer,
                        bool free_memory);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_MODULE_H_
