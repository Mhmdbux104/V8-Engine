// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VIRTUAL_MEMORY_SPACE_H_
#define V8_BASE_VIRTUAL_MEMORY_SPACE_H_

#include "include/v8-platform.h"
#include "src/base/base-export.h"
#include "src/base/compiler-specific.h"
#include "src/base/platform/platform.h"
#include "src/base/region-allocator.h"

namespace v8 {
namespace base {

using Address = uintptr_t;
constexpr Address kNullAddress = 0;

/*
 * The default virtual memory space and subspace implementation. These use the
 * proper OS primitives to manage page allocations and address space
 * reservations.
 */

// XX Root instance XXX. Conceptionally, there should only be one instance of
// this class per proces, although there are no issues with having multiple
// instances since the actual virtual address space management is performed by
// the kernel.
class V8_BASE_EXPORT VirtualMemorySpace
    : public NON_EXPORTED_BASE(::v8::VirtualMemorySpace) {
 public:
  VirtualMemorySpace();
  ~VirtualMemorySpace() override = default;

  size_t PageSize() override { return page_size_; }
  size_t AllocationGranularity() override { return allocation_granularity_; }

  Address GetBase() override { return 0; }
  size_t GetSize() override { return std::numeric_limits<uintptr_t>::max(); }

  bool IsSubspace() override { return false; }

  void SetRandomSeed(int64_t seed) override;

  Address GetRandomPageAddress() override;

  Address AllocatePages(Address hint, size_t size, size_t alignment,
                        PagePermissions access) override;

  bool FreePages(Address address, size_t size) override;

  bool SetPagePermissions(Address address, size_t size,
                          PagePermissions access) override;

  bool CanAllocateSubspaces() override;

  std::unique_ptr<v8::VirtualMemorySpace> AllocateSubspace(
      Address hint, size_t size, size_t alignment,
      PagePermissions max_permissions) override;

  bool ReleasePages(Address address, size_t size, size_t new_size) override;

  bool DiscardSystemPages(Address address, size_t size) override;

  bool DecommitPages(Address address, size_t size) override;

 private:
  const size_t page_size_;
  const size_t allocation_granularity_;
};

// Manages a previously reserved region of virtual address space.
class V8_BASE_EXPORT VirtualMemorySubspace
    : public NON_EXPORTED_BASE(::v8::VirtualMemorySpace) {
 public:
  ~VirtualMemorySubspace() override;

  size_t PageSize() override { return parent_space_->PageSize(); }
  size_t AllocationGranularity() override {
    return parent_space_->AllocationGranularity();
  }

  Address GetBase() override {
    return reinterpret_cast<Address>(reservation_.base());
  }
  size_t GetSize() override { return reservation_.size(); }

  bool IsSubspace() override { return true; }

  void SetRandomSeed(int64_t seed) override;

  Address GetRandomPageAddress() override;

  Address AllocatePages(Address hint, size_t size, size_t alignment,
                        PagePermissions permissions) override;

  bool FreePages(Address address, size_t size) override;

  bool SetPagePermissions(Address address, size_t size,
                          PagePermissions permissions) override;

  bool CanAllocateSubspaces() override { return true; }

  std::unique_ptr<v8::VirtualMemorySpace> AllocateSubspace(
      Address hint, size_t size, size_t alignment,
      PagePermissions max_permissions) override;

  bool ReleasePages(Address address, size_t size, size_t new_size) override;

  bool DiscardSystemPages(Address address, size_t size) override;

  bool DecommitPages(Address address, size_t size) override;

 private:
  // The VirtualMemorySpace class creates instances of this class when
  // allocating sub spaces.
  friend class v8::base::VirtualMemorySpace;

  // Called by child subspaces during destruction. Frees the allocated region in
  // the region allocation.
  void FreeSubspace(VirtualMemorySubspace* subspace);

  VirtualMemorySubspace(OS::AddressSpaceReservation reservation,
                        v8::VirtualMemorySpace* parent_space);

  // The address space reservation backing this virtual memory subspace.
  OS::AddressSpaceReservation reservation_;

  // Mutex guarding the non-threadsafe RegionAllocator and
  // RandomNumberGenerator.
  // In general, this mutex should be held throughout the entire execution of a
  // method. Otherwise, there is a risk XXX
  Mutex mutex_;

  // RegionAllocator to manage the virtual memory reservation and divide it into
  // further regions as necessary.
  RegionAllocator region_allocator_;

  // Random number generator for generating random addresses.
  RandomNumberGenerator rng_;

  // Pointer to the parent space.
  v8::VirtualMemorySpace* parent_space_;
};

}  // namespace base
}  // namespace v8
#endif  // V8_BASE_VIRTUAL_MEMORY_SPACE_H_
