// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MEMORY_H_
#define V8_HEAP_CPPGC_MEMORY_H_

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "src/base/macros.h"
#include "src/base/sanitizer/asan.h"
#include "src/base/sanitizer/msan.h"
#include "src/heap/cppgc/globals.h"

namespace cppgc {
namespace internal {

V8_NOINLINE DISABLE_ASAN void NoSanitizeMemset(void* address, char c,
                                               size_t bytes);

static constexpr uint8_t kZappedValue = 0xdc;

V8_INLINE void ZapMemory(void* address, size_t size) {
  // The lowest bit of the zapped value should be 0 so that zapped object are
  // never viewed as fully constructed objects.
  memset(address, kZappedValue, size);
}

V8_INLINE void CheckMemoryIsZapped(const void* address, size_t size) {
  for (size_t i = 0; i < size; i++) {
    CHECK_EQ(kZappedValue, reinterpret_cast<ConstAddress>(address)[i]);
  }
}

V8_INLINE void CheckMemoryIsZero(const void* address, size_t size) {
  for (size_t i = 0; i < size; i++) {
    CHECK_EQ(0, reinterpret_cast<ConstAddress>(address)[i]);
  }
}

// Together `SetMemoryAccessible()` and `SetMemoryInaccessible()` form the
// memory access model for allocation and free.

#if defined(V8_USE_MEMORY_SANITIZER) || defined(V8_USE_ADDRESS_SANITIZER) || \
    DEBUG

void SetMemoryAccessible(void* address, size_t size);
void SetMemoryInaccessible(void* address, size_t size);
void CheckMemoryIsInaccessible(const void* address, size_t size);

constexpr bool CheckMemoryIsInaccessibleIsNoop() {
#if defined(V8_USE_MEMORY_SANITIZER)

  return true;

#elif defined(V8_USE_ADDRESS_SANITIZER)

  return false;

#else  // Debug builds.

  return false;

#endif  // Debug builds.
}

#else

// Nothing to be done for release builds.
V8_INLINE void SetMemoryAccessible(void* address, size_t size) {}
V8_INLINE void CheckMemoryIsInaccessible(const void* address, size_t size) {}
constexpr bool CheckMemoryIsInaccessibleIsNoop() { return true; }

#if V8_HOST_ARCH_ARM64
V8_EXPORT_PRIVATE void NonTemporalClear(void* address, size_t size);
#endif  // V8_HOST_ARCH_ARM64

V8_INLINE void SetMemoryInaccessible(void* address, size_t size) {
#if V8_HOST_ARCH_ARM64 && 0
  if (size > 128) {
    static constexpr size_t kCacheLineSize = 64;
    const uintptr_t address_aligned =
        (reinterpret_cast<uintptr_t>(address) + kCacheLineSize - 1) &
        ~(kCacheLineSize - 1);
    const size_t head_size =
        address_aligned - reinterpret_cast<uintptr_t>(address);
    // CHECK_LT(head_size, 64);
    __builtin_memset(address, 0, head_size);
    const size_t block_size = (size - head_size) & ~(kCacheLineSize - 1);
    const size_t tail_size = (size - head_size) & (kCacheLineSize - 1);
    // CHECK_LT(tail_size, 64);
    // CHECK_EQ(tail_size + head_size + block_size, size);
    // if (block_size > 0) {
    // CHECK_EQ(block_size % 64, 0);
    NonTemporalClear(reinterpret_cast<void*>(address_aligned), block_size);
    //__builtin_memset(reinterpret_cast<void*>(address_aligned), 0, block_size);
    //}
    __builtin_memset(reinterpret_cast<void*>(address_aligned + block_size), 0,
                     tail_size);
  } else {
    memset(address, 0, size);
  }
#elif V8_HOST_ARCH_ARM64
  for (size_t i = 0; i < size; ++i) {
    // Should lower into stnp.
    __builtin_nontemporal_store(0, static_cast<uint8_t*>(address) + i);
  }
#else  // V8_HOST_ARCH_ARM64
  memset(address, 0, size);
#endif  // V8_HOST_ARCH_ARM64
}

#endif

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MEMORY_H_
