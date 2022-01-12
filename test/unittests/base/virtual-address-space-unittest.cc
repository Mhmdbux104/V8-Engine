// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/virtual-address-space.h"

#include "src/base/emulated-virtual-address-subspace.h"
#include "testing/gtest/include/gtest/gtest.h"

#if V8_OS_LINUX
#include <fcntl.h>
#include <sys/mman.h>
#elif V8_OS_WIN
#include <windows.h>
#endif

namespace v8 {
namespace base {

void TestPageAllocation(v8::VirtualAddressSpace* space) {
  // In multiples of the allocation_granularity.
  const size_t allocation_sizes[] = {1, 2, 3, 4, 5, 8, 16, 32, 64};

  std::vector<Address> allocations;
  for (size_t i = 0; i < arraysize(allocation_sizes); i++) {
    size_t size = allocation_sizes[i] * space->allocation_granularity();
    Address allocation = space->AllocatePages(
        VirtualAddressSpace::kNoHint, size, space->allocation_granularity(),
        PagePermissions::kReadWrite);
    CHECK(allocation);
    CHECK(allocation >= space->base());
    CHECK(allocation < space->base() + space->size());
    allocations.push_back(allocation);

    // This must not crash.
    memset(reinterpret_cast<void*>(allocation), 0x42, size);
  }

  for (size_t i = 0; i < arraysize(allocation_sizes); i++) {
    Address allocation = allocations[i];
    size_t size = allocation_sizes[i] * space->allocation_granularity();
    CHECK(space->FreePages(allocation, size));
  }
}

void TestSharedPageAllocation(v8::VirtualAddressSpace* space) {
  const size_t size = 2 * space->allocation_granularity();

  VirtualAddressSpace::PlatformSharedMemoryHandle handle;
#if V8_OS_LINUX
  const char* shm_name = "/V8_TestSharedPageAllocation";
  handle = shm_open(shm_name, O_RDWR | O_CREAT, S_IREAD | S_IWRITE);
  if (handle <= 0) return;
  CHECK_EQ(0, ftruncate(handle, size));
  CHECK_EQ(0, shm_unlink(shm_name));
#elif V8_OS_WIN
  handle = CreateFileMapping(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                             size, nullptr);
  CHECK(handle);
#else
  // Skip this test
  return;
#endif

  Address mapping1 =
      space->AllocateSharedPages(VirtualAddressSpace::kNoHint, size,
                                 PagePermissions::kReadWrite, handle, 0);
  CHECK(mapping1);
  Address mapping2 =
      space->AllocateSharedPages(VirtualAddressSpace::kNoHint, size,
                                 PagePermissions::kReadWrite, handle, 0);
  CHECK(mapping2);

  int value = 0x42;
  *reinterpret_cast<int*>(mapping1) = value;
  CHECK_EQ(value, *reinterpret_cast<int*>(mapping2));

  CHECK(space->FreeSharedPages(mapping1, size));
  CHECK(space->FreeSharedPages(mapping2, size));

#if V8_OS_LINUX
  CHECK_EQ(0, close(handle));
#elif V8_OS_WIN
  CHECK(CloseHandle(handle));
#endif
}

TEST(VirtualAddressSpaceTest, TestRootSpace) {
  VirtualAddressSpace vas;
  TestPageAllocation(&vas);
  TestSharedPageAllocation(&vas);
}

TEST(VirtualAddressSpaceTest, TestSubspace) {
  constexpr size_t kSubspaceSize = 16 * 1024 * 1024;  // 16 MB

  VirtualAddressSpace vas;

  if (!vas.CanAllocateSubspaces()) return;

  auto subspace = vas.AllocateSubspace(
      VirtualAddressSpace::kNoHint, kSubspaceSize, vas.allocation_granularity(),
      PagePermissions::kReadWriteExecute);
  CHECK(subspace);
  CHECK_NE(0, subspace->base());
  CHECK_EQ(kSubspaceSize, subspace->size());

  // Test that the parent space will not allocate pages inside the child space
  base::RandomNumberGenerator rng(::testing::FLAGS_gtest_random_seed);
  for (Address addr = subspace->base();
       addr < subspace->base() + subspace->size();
       addr += subspace->allocation_granularity()) {
    Address allocation = vas.AllocatePages(addr, vas.allocation_granularity(),
                                           vas.allocation_granularity(),
                                           PagePermissions::kNoAccess);
    if (allocation) {
      CHECK(allocation < subspace->base() ||
            allocation >= (subspace->base() + subspace->size()));
      CHECK(vas.FreePages(allocation, vas.allocation_granularity()));
    }
  }

  // Test that the child space can allocate and free private and shared pages
  TestPageAllocation(subspace.get());
  TestSharedPageAllocation(subspace.get());
}

TEST(VirtualAddressSpaceTest, TestEmulatedSubspace) {
  constexpr size_t kSubspaceSize = 16 * 1024 * 1024;            // 16 MB
  constexpr size_t kSubspaceReservationSize = 2 * 1024 * 1024;  // 2 MB

  VirtualAddressSpace parent;

  Address reservation = kNullAddress;
  for (int i = 0; i < 10; i++) {
    // Reserve the full size first, then free it again to ensure that there's
    // enough free space behind the final reservation.
    reservation = parent.AllocatePages(
        VirtualAddressSpace::kNoHint, kSubspaceSize,
        parent.allocation_granularity(), PagePermissions::kNoAccess);
    CHECK(reservation);
    CHECK(parent.FreePages(reservation, kSubspaceSize));
    Address hint = reservation;
    reservation = parent.AllocatePages(hint, kSubspaceReservationSize,
                                       parent.allocation_granularity(),
                                       PagePermissions::kNoAccess);
    if (reservation == hint) {
      break;
    } else {
      CHECK(parent.FreePages(reservation, kSubspaceReservationSize));
      reservation = kNullAddress;
    }
  }
  CHECK(reservation);

  EmulatedVirtualAddressSubspace subspace(
      &parent, reservation, kSubspaceReservationSize, kSubspaceSize);
  CHECK_EQ(reservation, subspace.base());
  CHECK_EQ(kSubspaceSize, subspace.size());

  TestPageAllocation(&subspace);
  TestSharedPageAllocation(&subspace);
}

}  // namespace base
}  // namespace v8
