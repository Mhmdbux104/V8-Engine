// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// AddressSanitizer support.

#ifndef V8_BASE_SANITIZER_ASAN_H_
#define V8_BASE_SANITIZER_ASAN_H_

#include <type_traits>

#include "src/base/macros.h"

#ifdef V8_USE_ADDRESS_SANITIZER

#include <sanitizer/asan_interface.h>

#if !defined(ASAN_POISON_MEMORY_REGION) || !defined(ASAN_UNPOISON_MEMORY_REGION)
#error \
    "ASAN_POISON_MEMORY_REGION and ASAN_UNPOISON_MEMORY_REGION must be defined"
#endif

#define DISABLE_ASAN __attribute__((no_sanitize_address))

// Check that all bytes in a memory region are poisoned. This is different from
// `__asan_region_is_poisoned()` which only requires a single byte in the region
// to be poisoned.
inline void AsanCheckMemoryRegionIsPoisoned(const void* start, size_t size) {
  // First, retrieve asan's internal shadow memory granularity.
  size_t shadow_scale;
  __asan_get_shadow_mapping(&shadow_scale, nullptr);
  DCHECK(shadow_scale);
  const size_t poisoning_granularity = 1 << shadow_scale;

  // Then, get the subregion by aligning up and down the input region by
  // poisoning granularity.
  char* const aligned_start = reinterpret_cast<char*>(
      (reinterpret_cast<uintptr_t>(start) + (poisoning_granularity - 1)) &
      ~(poisoning_granularity - 1));
  const intptr_t aligned_size =
      (static_cast<intptr_t>(size) -
       (aligned_start - static_cast<const char*>(start))) &
      ~(poisoning_granularity - 1);

  if (aligned_size <= 0) {
    // Provided region is too small to check poisoness.
    return;
  }

  // Finally, check every byte of this subregion.
  for (int i = 0; i < aligned_size; i++) {
    CHECK(__asan_address_is_poisoned(aligned_start + i));
  }
}

#define ASAN_CHECK_MEMORY_REGION_IS_POISONED(start, size) \
  AsanCheckMemoryRegionIsPoisoned(start, size)

#else  // !V8_USE_ADDRESS_SANITIZER

#define DISABLE_ASAN

#define ASAN_POISON_MEMORY_REGION(start, size)                      \
  static_assert(std::is_pointer<decltype(start)>::value,            \
                "static type violation");                           \
  static_assert(std::is_convertible<decltype(size), size_t>::value, \
                "static type violation");                           \
  USE(start, size)

#define ASAN_UNPOISON_MEMORY_REGION(start, size) \
  ASAN_POISON_MEMORY_REGION(start, size)

#define ASAN_CHECK_MEMORY_REGION_IS_POISONED(start, size) \
  ASAN_POISON_MEMORY_REGION(start, size)

#endif  // !V8_USE_ADDRESS_SANITIZER

#endif  // V8_BASE_SANITIZER_ASAN_H_
