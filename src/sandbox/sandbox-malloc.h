// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_SANDBOX_MALLOC_H_
#define V8_SANDBOX_SANDBOX_MALLOC_H_

#include "src/base/numerics/checked_math.h"
#include "src/init/isolate-group.h"

namespace v8 {
namespace internal {

// General-purpose memory allocator for in-sandbox memory.
//
// If the sandbox is not enabled, this will simply use base::Malloc.
//
// NOTE: This currently uses V8's own array buffer allocator (which is mainly
// used by d8). However, that is a fairly inefficient allocator. In the future
// it would be nice to have a "real" allocator for this purpose instead.
//
// NOTE: this allocator must only be used for UNTRUSTED memory as an attacker
// can corrupt the contents of the returned buffers arbitrarily. As such, it is
// for example generally unsafe to store any pointers in the returned memory.

inline void* SandboxAlloc(size_t size) {
#ifdef V8_ENABLE_SANDBOX
  auto allocator =
      IsolateGroup::GetDefault()->GetSandboxedArrayBufferAllocator();
  return allocator->Allocate(size);
#else
  return base::Malloc(size);
#endif  // V8_ENABLE_SANDBOX
}

inline void* SandboxAlloc(size_t num_elements, size_t element_size) {
  size_t size = base::CheckMul(num_elements, element_size).ValueOrDie();
  return SandboxAlloc(size);
}

inline void SandboxFree(void* ptr) {
#ifdef V8_ENABLE_SANDBOX
  auto allocator =
      IsolateGroup::GetDefault()->GetSandboxedArrayBufferAllocator();
  allocator->Free(ptr);
#else
  return base::Free(ptr);
#endif  // V8_ENABLE_SANDBOX
}

// Deleter struct for use with std::unique_ptr:
//
// std::unique_ptr<int, SandboxFreeDeleter> foo_ptr(
//     static_cast<int*>(SandboxAlloc(sizeof(int))));
struct SandboxFreeDeleter {
  inline void operator()(void* p) const { SandboxFree(p); }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_SANDBOX_MALLOC_H_
