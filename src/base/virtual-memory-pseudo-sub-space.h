// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VIRTUAL_MEMORY_PSEUDO_SUB_SPACE_H_
#define V8_BASE_VIRTUAL_MEMORY_PSEUDO_SUB_SPACE_H_

#include "include/v8-platform.h"
#include "src/base/base-export.h"
#include "src/base/compiler-specific.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"
#include "src/base/region-allocator.h"

namespace v8 {
namespace base {

// A pseudo subspace that doesn't actually reserve any virtual memory, but
// attempts to emulate a subspace by using page allocatio hints.
class V8_BASE_EXPORT VirtualMemoryPseudoSubSpace
    : public NON_EXPORTED_BASE(::v8::VirtualMemorySpace) {
 public:
  using Address = uintptr_t;

  ~VirtualMemoryPseudoSubSpace() override = default;

  size_t PageSize() override { return parent_space_->PageSize(); }

  void* GetBase() override { return reservation_.base(); }
  size_t GetSize() override { return reservation_.size(); }

  void SetRandomSeed(int64_t seed) override {
    MutexGuard guard(&mutex_);
    rng_.SetSeed(seed);
  }

  void* GetRandomPageAddress() override {
    MutexGuard guard(&mutex_);
    Address addr =
        rng_.NextInt64() % GetSize() + reinterpret_cast<Address>(GetBase());
    addr = RoundDown(addr, PageSize());
    return reinterpret_cast<void*>(addr);
  }

  void* AllocatePages(void* hint, size_t size, size_t alignment,
                      PagePermissions permissions) override;

  bool AllocatePagesAt(void* address, size_t size,
                       PagePermissions permissions) override;

  bool FreePages(void* address, size_t size) override;

  bool SetPagePermissions(void* address, size_t size,
                          PagePermissions permissions) override;

  bool CanAllocateSubSpaces() override { return true; }

  std::unique_ptr<v8::VirtualMemorySpace> AllocateSubSpace(
      void* hint, size_t size, size_t alignment) override;

  bool ReleasePages(void* address, size_t size, size_t new_size) override;

  bool DiscardSystemPages(void* address, size_t size) override;

  bool DecommitPages(void* address, size_t size) override;

 protected:
  bool FreeSubSpace() override;

 private:
  // The VirtualMemorySpace class creates instances of this class when
  // allocating sub spaces.
  friend class v8::base::VirtualMemorySpace;

  VirtualMemorySubSpace(OS::AddressSpaceReservation reservation,
                        v8::VirtualMemorySpace* parent_space);

  // The address space reservation backing this virtual memory sub-space.
  OS::AddressSpaceReservation reservation_;

  // Pointer to the parent space. Used to free the virtual memory reservation
  // when this instance is destroyed.
  v8::VirtualMemorySpace* parent_space_;

  // Mutex guarding the non-threadsafe RegionAllocator and
  // RandomNumberGenerator.
  v8::base::Mutex mutex_;

  // RegionAllocator to manage the virtual memory space and divide it into
  // further regions as necessary.
  RegionAllocator region_allocator_;

  // Random number generator for generating random addresses.
  base::RandomNumberGenerator rng_;

  void* AllocateRegion(void* hint, size_t size, size_t alignment);
  bool FreeRegion(void* address, size_t size);
};

}  // namespace base
}  // namespace v8
#endif  // V8_BASE_VIRTUAL_MEMORY_PSEUDO_SUB_SPACE_H_
