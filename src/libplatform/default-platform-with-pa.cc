// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/default-platform-with-pa.h"

#if V8_USE_PARTITION_ALLOC
#include "base/allocator/partition_allocator/partition_alloc.h"

namespace v8 {
namespace platform {

namespace {

class PartitionAllocBacking : public ZoneBackingAllocator {
 public:
  static PartitionAllocBacking* instance();

  MallocFn GetMallocFn() const override {
    return &PartitionAllocBacking::Malloc;
  }

  FreeFn GetFreeFn() const override { return &PartitionAllocBacking::Free; }

 private:
  PartitionAllocBacking() {
    partition_allocator_.init({
        partition_alloc::PartitionOptions::AlignedAlloc::kDisallowed,
        partition_alloc::PartitionOptions::ThreadCache::kDisabled,
        partition_alloc::PartitionOptions::Quarantine::kDisallowed,
        partition_alloc::PartitionOptions::Cookie::kAllowed,
        partition_alloc::PartitionOptions::BackupRefPtr::kDisabled,
        partition_alloc::PartitionOptions::BackupRefPtrZapping::kDisabled,
        partition_alloc::PartitionOptions::UseConfigurablePool::kNo,
    });
  }

  static void* Malloc(size_t size) {
    return PartitionAllocBacking::instance()
        ->partition_allocator_.root()
        ->AllocWithFlagsNoHooks(0, size, partition_alloc::PartitionPageSize());
  }

  static void Free(void* ptr) {
    partition_alloc::ThreadSafePartitionRoot::FreeNoHooks(ptr);
  }

  partition_alloc::PartitionAllocator partition_allocator_;
};

PartitionAllocBacking* PartitionAllocBacking::instance() {
  static PartitionAllocBacking s_instance;
  return &s_instance;
}

}  // namespace

ZoneBackingAllocator* DefaultPlatformWithPA::GetZoneBackingAllocator() {
  return PartitionAllocBacking::instance();
}

}  // namespace platform
}  // namespace v8

#endif  // V8_USE_PARTITION_ALLOC
