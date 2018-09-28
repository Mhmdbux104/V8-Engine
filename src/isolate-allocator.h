// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ISOLATE_ALLOCATOR_H_
#define V8_ISOLATE_ALLOCATOR_H_

#include "src/allocation.h"
#include "src/base/bounded-page-allocator.h"
#include "src/base/page-allocator.h"
#include "src/globals.h"

namespace v8 {

// Forward declarations.
namespace base {
class BoundedPageAllocator;
}

namespace internal {

// TODO(ishell):
//
// Note: The implementation is inherently not thread safe. Do not use
// from multi-threaded code.
class V8_EXPORT_PRIVATE IsolateAllocator final {
 public:
  enum Mode {
    // Allocate memory in C++ heap using default new/delete operators.
    kAllocateInCppHeap,

    // Allocate memory in a committed region of a V8 heap reservation.
    kAllocateInV8Heap,

#ifdef V8_COMPRESS_POINTERS
    kDefaultMode = kAllocateInV8Heap,
#else
    // kDefaultMode = kAllocateInCppHeap,
    kDefaultMode = kAllocateInV8Heap,
#endif
  };

  static std::unique_ptr<IsolateAllocator> New(Mode mode = kDefaultMode) {
    return base::make_unique<IsolateAllocator>(mode);
  }

  explicit IsolateAllocator(Mode mode);
  ~IsolateAllocator() = default;

  void* New(size_t size);
  void Delete(void* pointer);

  v8::PageAllocator* page_allocator() { return page_allocator_; }
  const base::AddressRegion& committed_region() { return committed_region_; }

 private:
  v8::PageAllocator* page_allocator_ = nullptr;
  std::unique_ptr<base::BoundedPageAllocator> page_allocator_instance_;
  VirtualMemory reservation_;

  // Bump pointer allocation support for New/Delete calls.
  base::AddressRegion committed_region_;
  Address allocation_top_ = 0;
};

// IsolateSatelliteObject is an abstraction that helps define classes of objects
// allocated by the IsolateAllocator. Use it as a base class.
class V8_EXPORT_PRIVATE IsolateSatelliteObject {
 public:
  // Allocate a new ZoneObject of 'size' bytes in the Zone.
  V8_INLINE void* operator new(size_t size, IsolateAllocator* isalloc) {
    return isalloc->New(size);
  }
  V8_INLINE void operator delete(void* pointer, IsolateAllocator* isalloc) {
    isalloc->Delete(pointer);
  }

 private:
  void* operator new(size_t size) = delete;
  void operator delete(void*) = delete;
  void operator delete(void*, size_t) = delete;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_ISOLATE_ALLOCATOR_H_
