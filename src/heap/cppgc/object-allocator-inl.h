// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_OBJECT_ALLOCATOR_INL_H_
#define V8_HEAP_CPPGC_OBJECT_ALLOCATOR_INL_H_

#include <atomic>

#include "src/base/logging.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page-inl.h"
#include "src/heap/cppgc/object-allocator.h"
#include "src/heap/cppgc/object-start-bitmap-inl.h"
#include "src/heap/cppgc/object-start-bitmap.h"
#include "src/heap/cppgc/sanitizers.h"

namespace cppgc {
namespace internal {

inline HeapObjectHeader* ConstructObjectHeaderInNewLab(
    NormalPageSpace::LinearAllocationBuffer& lab,  // NOLINT(runtime/references)
    GCInfoIndex gcinfo, size_t size) {
  static_assert(__atomic_always_lock_free(sizeof(HeapObjectHeader), nullptr),
                "HeapObjectHeader must stay lock free. Change after C++17");

  const auto as_atomic = [](Address addr) {
    return reinterpret_cast<std::atomic<HeapObjectHeader>*>(addr);
  };

  Address raw = lab.Allocate(size);
  if (lab.size()) {
    // First, construct freelist object header located after the new object.
    DCHECK_LE(sizeof(HeapObjectHeader), lab.size());
    as_atomic(lab.start())
        ->store(HeapObjectHeader(lab.size(), kFreeListGCInfoIndex),
                std::memory_order_relaxed);
  }

  // Then, construct object header for the new object.
  as_atomic(raw)->store(HeapObjectHeader(size, gcinfo),
                        std::memory_order_release);
  SET_MEMORY_ACCESIBLE(static_cast<Address>(raw) + sizeof(HeapObjectHeader),
                       size - sizeof(HeapObjectHeader));
  return reinterpret_cast<HeapObjectHeader*>(raw);
}

void* ObjectAllocator::AllocateObject(size_t size, GCInfoIndex gcinfo) {
  DCHECK(is_allocation_allowed());
  const size_t allocation_size =
      RoundUp<kAllocationGranularity>(size + sizeof(HeapObjectHeader));
  const RawHeap::RegularSpaceType type =
      GetInitialSpaceIndexForSize(allocation_size);
  return AllocateObjectOnSpace(NormalPageSpace::From(raw_heap_->Space(type)),
                               allocation_size, gcinfo);
}

void* ObjectAllocator::AllocateObject(size_t size, GCInfoIndex gcinfo,
                                      CustomSpaceIndex space_index) {
  DCHECK(is_allocation_allowed());
  const size_t allocation_size =
      RoundUp<kAllocationGranularity>(size + sizeof(HeapObjectHeader));
  return AllocateObjectOnSpace(
      NormalPageSpace::From(raw_heap_->CustomSpace(space_index)),
      allocation_size, gcinfo);
}

// static
RawHeap::RegularSpaceType ObjectAllocator::GetInitialSpaceIndexForSize(
    size_t size) {
  if (size < 64) {
    if (size < 32) return RawHeap::RegularSpaceType::kNormal1;
    return RawHeap::RegularSpaceType::kNormal2;
  }
  if (size < 128) return RawHeap::RegularSpaceType::kNormal3;
  return RawHeap::RegularSpaceType::kNormal4;
}

void* ObjectAllocator::AllocateObjectOnSpace(NormalPageSpace* space,
                                             size_t size, GCInfoIndex gcinfo) {
  DCHECK_LT(0u, gcinfo);

  NormalPageSpace::LinearAllocationBuffer& current_lab =
      space->linear_allocation_buffer();
  if (current_lab.size() < size) {
    return OutOfLineAllocate(space, size, gcinfo);
  }

  auto* header = ConstructObjectHeaderInNewLab(current_lab, gcinfo, size);
  NormalPage::From(BasePage::FromPayload(header))
      ->object_start_bitmap()
      .SetBit(reinterpret_cast<ConstAddress>(header));

  return header->Payload();
}
}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_OBJECT_ALLOCATOR_INL_H_
