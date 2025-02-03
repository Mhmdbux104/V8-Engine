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

#if 1
inline void* NonTemporalClearDCZVA(void* s, size_t n) {
  uint8_t* dest = static_cast<uint8_t*>(s);
  uint64_t* dest_aligned = reinterpret_cast<uint64_t*>(dest);

  // Handle leading unaligned bytes
  size_t leading_bytes = reinterpret_cast<uintptr_t>(dest) % 8;
  if (leading_bytes) {
    size_t bytes_to_fill = std::min(8 - leading_bytes, n);
    for (size_t i = 0; i < bytes_to_fill; ++i) {
      dest[i] = 0;
    }
    dest += bytes_to_fill;
    n -= bytes_to_fill;
  }

  // Use "dc zva" for aligned 64-byte blocks
  size_t aligned_blocks = n / 64;
  for (size_t i = 0; i < aligned_blocks; ++i) {
    asm volatile("dc zva, %0" : "+r"(dest_aligned) : : "memory");
    dest_aligned += 8; // Increment by 8 uint64_t (64 bytes)
    n -= 64;
  }

  // Handle remaining aligned 8-byte blocks (can be optimized further if needed)
  size_t aligned_8byte_blocks = n / 8;
  for (size_t i = 0; i < aligned_8byte_blocks; ++i) {
    *dest_aligned = 0; // Direct zeroing
    dest_aligned++;
    n -= 8;
  }

  // Handle trailing unaligned bytes
  for (size_t i = 0; i < n; ++i) {
    dest[i] = 0;
  }

  return s;
}
#endif
#endif  // V8_HOST_ARCH_ARM64

V8_INLINE void SetMemoryInaccessible(void* address, size_t size) {
#if V8_HOST_ARCH_ARM64
#if 1
  if (size > 128) {
    static constexpr size_t kCacheLineSize = 64;
    uintptr_t address_aligned =
        (reinterpret_cast<uintptr_t>(address) + kCacheLineSize - 1) &
        ~(kCacheLineSize - 1);
    const size_t head_size =
        address_aligned - reinterpret_cast<uintptr_t>(address);
    // CHECK_LT(head_size, 64);
    __builtin_memset(address, 0, head_size);
    const size_t aligned_blocks_size =
        (size - head_size) & ~(kCacheLineSize - 1);
    const size_t tail_size = (size - head_size) & (kCacheLineSize - 1);
    // CHECK_LT(tail_size, 64);
    // CHECK_EQ(tail_size + head_size + block_size, size);
    // if (block_size > 0) {
    // CHECK_EQ(block_size % 64, 0);
    // char* char_address = (char*) address;
    // size_t aligned_blocks = size / 64;
    for (size_t i = 0; i < aligned_blocks_size / kCacheLineSize; ++i) {
      asm volatile("dc zva, %0" : "+r"(address_aligned) : : "memory");
      address_aligned += kCacheLineSize;
    }
    // NonTemporalClear(reinterpret_cast<void*>(address_aligned), block_size);
    //__builtin_memset(reinterpret_cast<void*>(address_aligned), 0, block_size);
    __builtin_memset(reinterpret_cast<void*>(address_aligned), 0, tail_size);
  } else {
    memset(address, 0, size);
  }
#endif
  //NonTemporalClearDCZVA(address, size);
#else  // V8_HOST_ARCH_ARM64
  memset(address, 0, size);
#endif  // V8_HOST_ARCH_ARM64
}

#endif

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MEMORY_H_
