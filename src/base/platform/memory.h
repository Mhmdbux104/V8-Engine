// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_PLATFORM_MEMORY_H_
#define V8_BASE_PLATFORM_MEMORY_H_

#include <cstddef>
#include <cstdlib>

#include "include/v8config.h"

#if defined(V8_OS_STARBOARD)
#include "starboard/memory.h"
#endif

#if V8_OS_DARWIN
#include <malloc/malloc.h>
#else  // !V8_OS_DARWIN
#include <malloc.h>
#endif  // !V8_OS_DARWIN

#if (defined(V8_OS_POSIX) && !defined(V8_OS_AIX)) || defined(V8_OS_WIN)
#define V8_HAS_MALLOC_USABLE_SIZE 1
#endif

namespace v8::base {

inline void* Malloc(size_t size) {
#if !defined(V8_OS_STARBOARD)
#if V8_OS_AIX && _LINUX_SOURCE_COMPAT
  // Work around for GCC bug on AIX.
  // See: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=79839
  return__linux_malloc(length);
#else   // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
  return malloc(size);
#endif  // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
#else   // defined(V8_OS_STARBOARD)
  return SbMemoryAllocate(size);
#endif  // defined(V8_OS_STARBOARD)
}

inline void* Realloc(void* memory, size_t size) {
#if !defined(V8_OS_STARBOARD)
#if V8_OS_AIX && _LINUX_SOURCE_COMPAT
  // Work around for GCC bug on AIX, see Malloc().
  return __linux_realloc(data, new_length);
#else   // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
  return realloc(memory, size);
#endif  // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
#else   // defined(V8_OS_STARBOARD)
  return SbMemoryReallocate(memory, size);
#endif  // defined(V8_OS_STARBOARD)
}

inline void Free(void* memory) {
#if !defined(V8_OS_STARBOARD)
  return free(memory);
#else   // defined(V8_OS_STARBOARD)
  return SbMemoryDeallocate(memory);
#endif  // defined(V8_OS_STARBOARD)
}

inline void* Calloc(size_t count, size_t size) {
#if !defined(V8_OS_STARBOARD)
#if V8_OS_AIX && _LINUX_SOURCE_COMPAT
  // Work around for GCC bug on AIX, see Malloc().
  return __linux_calloc(count, size);
#else   // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
  return calloc(count, size);
#endif  // !(V8_OS_AIX && _LINUX_SOURCE_COMPAT)
#else   // defined(V8_OS_STARBOARD)
  return SbMemoryCalloc(count, size);
#endif  // defined(V8_OS_STARBOARD)
}

#ifdef V8_HAS_MALLOC_USABLE_SIZE

// Note that the use of additional bytes that deviate from the original
// `Malloc()` request returned by `MallocUsableSize()` is not UBSan-safe. Use
// `AllocateAtLeast()` for a safe version.
inline size_t MallocUsableSize(void* ptr) {
#if defined(V8_OS_WIN)
  return _msize(ptr);
#elif defined(V8_OS_DARWIN)
  return malloc_size(ptr);
#else   // General POSIX.
  return malloc_usable_size(ptr);
#endif  //  General POSIX.
}

#endif  // V8_HAS_MALLOC_USABLE_SIZE

// Mimics C++23 `allocation_result`.
template <class Pointer>
struct AllocationResult {
  Pointer ptr;
  size_t count;
};

// Allocates at least `n * sizeof(T)` uninitialized storage but may allocate
// more which is indicated by the return value. Mimics C++23
// `allocate_ate_least()`.
template <typename T>
V8_NODISCARD AllocationResult<T*> AllocateAtLeast(size_t n) {
  const size_t min_wanted_size = n * sizeof(T);
  auto* memory = static_cast<T*>(Malloc(min_wanted_size));
#ifndef V8_HAS_MALLOC_USABLE_SIZE
  return {memory, min_wanted_size};
#else  // V8_HAS_MALLOC_USABLE_SIZE
  const size_t usable_size = MallocUsableSize(memory);
#ifdef V8_USE_UNDEFINED_BEHAVIOR_SANITIZER
  // UBSan (specifically, -fsanitize=bounds) assumes that any access outside
  // of the requested size for malloc is UB and will trap in ud2 instructions.
  // This can be worked around by using `Realloc()` on the specific memory
  // region, assuming that the allocator doesn't actually reallocate the
  // buffer.
  if (usable_size != min_wanted_size) {
    CHECK_EQ(static_cast<T*>(Realloc(memory, usable_size)), memory);
  }
#endif  // V8_USE_UNDEFINED_BEHAVIOR_SANITIZER
  return {memory, usable_size};
#endif  // V8_HAS_MALLOC_USABLE_SIZE
}

}  // namespace v8::base

#endif  // V8_BASE_PLATFORM_MEMORY_H_
