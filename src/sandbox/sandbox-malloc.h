// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_SANDBOX_MALLOC_H_
#define V8_SANDBOX_SANDBOX_MALLOC_H_

#include "src/init/isolate-group.h"

namespace v8 {
namespace internal {

// General-purpose memory allocator for in-sandbox memory.
//
// NOTE: This currently simply uses V8's own array buffer allocator (which is
// mainly used by d8). However, that is a fairly inefficient allocator
// implementation. In the future it would be nice to have a "real" allocator
// for this purpose instead.
//
// NOTE: this allocator must only be used for UNTRUSTED memory as an attacker
// can corrupt the contents of the returned buffers arbitrarily. As such, it is
// for example generally unsafe to store any pointers in the returned memory.

inline void* SandboxAlloc(size_t size) {
  auto allocator =
      IsolateGroup::GetDefault()->GetSandboxedArrayBufferAllocator();
  return allocator->Allocate(size);
}

inline void SandboxFree(void* ptr) {
  auto allocator =
      IsolateGroup::GetDefault()->GetSandboxedArrayBufferAllocator();
  allocator->Free(ptr);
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
