// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <lib/zx/resource.h>
#include <lib/zx/thread.h>
#include <lib/zx/vmar.h>
#include <lib/zx/vmo.h>

#include "src/base/bits.h"
#include "src/base/macros.h"
#include "src/base/platform/platform-posix-time.h"
#include "src/base/platform/platform-posix.h"
#include "src/base/platform/platform.h"

namespace v8 {
namespace base {

namespace {

zx_vm_option_t GetProtectionFromMemoryPermission(OS::MemoryPermission access) {
  switch (access) {
    case OS::MemoryPermission::kNoAccess:
    case OS::MemoryPermission::kNoAccessWillJitLater:
      return 0;  // no permissions
    case OS::MemoryPermission::kRead:
      return ZX_VM_PERM_READ;
    case OS::MemoryPermission::kReadWrite:
      return ZX_VM_PERM_READ | ZX_VM_PERM_WRITE;
    case OS::MemoryPermission::kReadWriteExecute:
      return ZX_VM_PERM_READ | ZX_VM_PERM_WRITE | ZX_VM_PERM_EXECUTE;
    case OS::MemoryPermission::kReadExecute:
      return ZX_VM_PERM_READ | ZX_VM_PERM_EXECUTE;
  }
  UNREACHABLE();
}

void* AllocateInternal(const zx::vmar& vmar, size_t page_size,
                       size_t vmar_offset, bool vmar_offset_is_hint,
                       size_t size, size_t alignment,
                       OS::MemoryPermission access) {
  DCHECK_EQ(0, size % page_size);
  DCHECK_EQ(0, alignment % page_size);
  DCHECK_EQ(0, vmar_offset % alignment);

  // Add the maximum misalignment so we are guaranteed an aligned base address.
  size_t request_size = size + (alignment - page_size);

  zx::vmo vmo;
  if (zx::vmo::create(request_size, 0, &vmo) != ZX_OK) {
    return nullptr;
  }
  static const char kVirtualMemoryName[] = "v8-virtualmem";
  vmo.set_property(ZX_PROP_NAME, kVirtualMemoryName,
                   strlen(kVirtualMemoryName));

  // Always call zx_vmo_replace_as_executable() in case the memory will need
  // to be marked as executable in the future.
  // TOOD(https://crbug.com/v8/8899): Only call this when we know that the
  // region will need to be marked as executable in the future.
  if (vmo.replace_as_executable(zx::resource(), &vmo) != ZX_OK) {
    return nullptr;
  }

  zx_vm_option_t options = GetProtectionFromMemoryPermission(access);

  if (vmar_offset != 0) {
    options |= ZX_VM_SPECIFIC;
  }

  zx_vaddr_t reservation;
  zx_status_t status =
      vmar.map(options, vmar_offset, vmo, 0, request_size, &reservation);
  if (status != ZX_OK && vmar_offset != 0 && vmar_offset_is_hint) {
    // Retry without the hint, if we supplied one.
    options &= ~(ZX_VM_SPECIFIC);
    status = vmar.map(options, 0, vmo, 0, request_size, &reservation);
  }
  if (status != ZX_OK) {
    return nullptr;
  }

  uint8_t* base = reinterpret_cast<uint8_t*>(reservation);
  uint8_t* aligned_base = reinterpret_cast<uint8_t*>(
      RoundUp(reinterpret_cast<uintptr_t>(base), alignment));

  // Unmap extra memory reserved before and after the desired block.
  if (aligned_base != base) {
    DCHECK_LT(base, aligned_base);
    size_t prefix_size = static_cast<size_t>(aligned_base - base);
    vmar.unmap(reinterpret_cast<uintptr_t>(base), prefix_size);
    request_size -= prefix_size;
  }

  size_t aligned_size = RoundUp(size, page_size);

  if (aligned_size != request_size) {
    DCHECK_LT(aligned_size, request_size);
    size_t suffix_size = request_size - aligned_size;
    vmar.unmap(reinterpret_cast<uintptr_t>(aligned_base + aligned_size),
               suffix_size);
    request_size -= suffix_size;
  }

  DCHECK(aligned_size == request_size);
  return static_cast<void*>(aligned_base);
}

bool FreeInternal(const zx::vmar& vmar, size_t page_size, void* address,
                  const size_t size) {
  DCHECK_EQ(0, reinterpret_cast<uintptr_t>(address) % page_size);
  DCHECK_EQ(0, size % page_size);
  return vmar.unmap(reinterpret_cast<uintptr_t>(address), size) == ZX_OK;
}

bool ReleaseInternal(const zx::vmar& vmar, size_t page_size, void* address,
                     size_t size) {
  DCHECK_EQ(0, reinterpret_cast<uintptr_t>(address) % page_size);
  DCHECK_EQ(0, size % page_size);
  return vmar.unmap(reinterpret_cast<uintptr_t>(address), size) == ZX_OK;
}

bool SetPermissionsInternal(const zx::vmar& vmar, size_t page_size,
                            void* address, size_t size,
                            OS::MemoryPermission access) {
  DCHECK_EQ(0, reinterpret_cast<uintptr_t>(address) % page_size);
  DCHECK_EQ(0, size % page_size);
  uint32_t prot = GetProtectionFromMemoryPermission(access);
  return vmar.protect(prot, reinterpret_cast<uintptr_t>(address), size) ==
         ZX_OK;
}

bool DiscardSystemPagesInternal(const zx::vmar& vmar, size_t page_size,
                                void* address, size_t size) {
  DCHECK_EQ(0, reinterpret_cast<uintptr_t>(address) % page_size);
  DCHECK_EQ(0, size % page_size);
  uint64_t address_int = reinterpret_cast<uint64_t>(address);
  return vmar.op_range(ZX_VMO_OP_DECOMMIT, address_int, size, nullptr, 0) ==
         ZX_OK;
}

zx_status_t CreateAddressSpaceReservationInternal(
    const zx::vmar& vmar, size_t page_size, size_t vmar_offset,
    bool vmar_offset_is_hint, size_t size, size_t alignment,
    OS::MemoryPermission max_permission, zx::vmar* child,
    zx_vaddr_t* child_addr) {
  DCHECK_EQ(0, size % page_size);
  DCHECK_EQ(0, alignment % page_size);
  DCHECK_EQ(0, vmar_offset % alignment);

  // TODO(v8) determine these based on max_permission.
  zx_vm_option_t options = ZX_VM_CAN_MAP_READ | ZX_VM_CAN_MAP_WRITE |
                           ZX_VM_CAN_MAP_EXECUTE | ZX_VM_CAN_MAP_SPECIFIC;

  if (vmar_offset != 0) {
    options |= ZX_VM_SPECIFIC;
  }

  zx_status_t status =
      vmar.allocate(options, vmar_offset, size, child, child_addr);
  if (status != ZX_OK && vmar_offset != 0 && vmar_offset_is_hint) {
    // Retry without the hint, if we supplied one.
    options &= ~(ZX_VM_SPECIFIC);

    // The alignment must be one of the ZX_VM_ALIGN_X constants.
    // See zircon/system/public/zircon/types.h.
    static_assert(
        ZX_VM_ALIGN_1KB == (10 << ZX_VM_ALIGN_BASE),
        "Fuchsia's ZX_VM_ALIGN_1KB constant doesn't match expected value");
    static_assert(
        ZX_VM_ALIGN_4GB == (32 << ZX_VM_ALIGN_BASE),
        "Fuchsia's ZX_VM_ALIGN_4GB constant doesn't match expected value");
    size_t alignment_log2 = 0;
    for (int shift = 10; shift <= 32; shift++) {
      if (alignment == (size_t{1} << shift)) {
        alignment_log2 = shift;
        break;
      }
    }
    if (alignment_log2 == 0) return status;
    options |= (alignment_log2 << ZX_VM_ALIGN_BASE);
    status = vmar.allocate(options, 0, size, child, child_addr);
  }

  return status;
}

}  // namespace

TimezoneCache* OS::CreateTimezoneCache() {
  return new PosixDefaultTimezoneCache();
}

// static
void* OS::Allocate(void* address, size_t size, size_t alignment,
                   MemoryPermission access) {
  constexpr bool vmar_offset_is_hint = true;
  return AllocateInternal(*zx::vmar::root_self(), AllocatePageSize(),
                          reinterpret_cast<uint64_t>(address),
                          vmar_offset_is_hint, size, alignment, access);
}

// static
bool OS::Free(void* address, const size_t size) {
  return FreeInternal(*zx::vmar::root_self(), AllocatePageSize(), address,
                      size);
}

// static
bool OS::Release(void* address, size_t size) {
  return ReleaseInternal(*zx::vmar::root_self(), CommitPageSize(), address,
                         size);
}

// static
bool OS::SetPermissions(void* address, size_t size, MemoryPermission access) {
  return SetPermissionsInternal(*zx::vmar::root_self(), CommitPageSize(),
                                address, size, access);
}

// static
bool OS::DiscardSystemPages(void* address, size_t size) {
  return DiscardSystemPagesInternal(*zx::vmar::root_self(), CommitPageSize(),
                                    address, size);
}

// static
bool OS::DecommitPages(void* address, size_t size) {
  // We rely on DiscardSystemPages decommitting the pages immediately (via
  // ZX_VMO_OP_DECOMMIT) so that they are guaranteed to be zero-initialized
  // should they be accessed again later on.
  return SetPermissions(address, size, MemoryPermission::kNoAccess) &&
         DiscardSystemPages(address, size);
}

// static
bool OS::CanReserveAddressSpace() { return true; }

// static
OS::AddressSpaceReservation OS::CreateAddressSpaceReservation(
    void* hint, size_t size, size_t alignment,
    MemoryPermission max_permission) {
  zx::vmar child;
  zx_vaddr_t child_addr;
  uint64_t vmar_offset = reinterpret_cast<uint64_t>(hint);
  constexpr bool vmar_offset_is_hint = true;
  zx_status_t status = CreateAddressSpaceReservationInternal(
      *zx::vmar::root_self(), AllocatePageSize(), vmar_offset,
      vmar_offset_is_hint, size, alignment, max_permission, &child,
      &child_addr);
  if (status != ZX_OK) return AddressSpaceReservation();
  constexpr bool is_sub_reservation = false;
  return AddressSpaceReservation(reinterpret_cast<void*>(child_addr), size,
                                 is_sub_reservation, child.release());
}

// static
OS::AddressSpaceReservation OS::CreateAddressSpaceReservation(
    AddressSpaceReservation& reservation, void* address, size_t size,
    MemoryPermission max_permission) {
  DCHECK(reservation.contains(address, size));

  zx::vmar child;
  zx_vaddr_t child_addr;
  size_t vmar_offset = 0;
  if (address != 0) {
    vmar_offset = reinterpret_cast<size_t>(address) -
                  reinterpret_cast<size_t>(reservation.base());
  }
  constexpr bool vmar_offset_is_hint = false;
  zx_status_t status = CreateAddressSpaceReservationInternal(
      *zx::unowned_vmar(reservation.vmar()), AllocatePageSize(), vmar_offset,
      vmar_offset_is_hint, size, AllocatePageSize(), max_permission, &child,
      &child_addr);
  if (status != ZX_OK) return AddressSpaceReservation();
  DCHECK_EQ(reinterpret_cast<void*>(child_addr), address);
  constexpr bool is_sub_reservation = true;
  return AddressSpaceReservation(reinterpret_cast<void*>(child_addr), size,
                                 is_sub_reservation, child.release());
}

// static
bool OS::FreeAddressSpaceReservation(AddressSpaceReservation& reservation) {
  // Destroy the vmar and release the handle.
  zx::vmar vmar(reservation.vmar());
  return vmar->destroy() == ZX_OK;
}

// static
bool OS::Allocate(AddressSpaceReservation& reservation, void* address,
                  size_t size, MemoryPermission access) {
  DCHECK(reservation.contains(address, size));
  size_t vmar_offset = 0;
  if (address != 0) {
    vmar_offset = reinterpret_cast<size_t>(address) -
                  reinterpret_cast<size_t>(reservation.base());
  }
  constexpr bool vmar_offset_is_hint = false;
  void* allocation = AllocateInternal(
      *zx::unowned_vmar(reservation.vmar()), AllocatePageSize(), vmar_offset,
      vmar_offset_is_hint, size, AllocatePageSize(), access);
  DCHECK(!allocation || allocation == address);
  return allocation != nullptr;
}

// static
bool OS::Free(AddressSpaceReservation& reservation, void* address,
              size_t size) {
  DCHECK(reservation.contains(address, size));
  return FreeInternal(*zx::unowned_vmar(reservation.vmar()), AllocatePageSize(),
                      address, size);
}

// static
bool OS::Release(AddressSpaceReservation& reservation, void* address,
                 size_t size) {
  DCHECK(reservation.contains(address, size));
  return ReleaseInternal(*zx::unowned_vmar(reservation.vmar()),
                         CommitPageSize(), address, size);
}

// static
bool OS::SetPermissions(AddressSpaceReservation& reservation, void* address,
                        size_t size, MemoryPermission access) {
  DCHECK(reservation.contains(address, size));
  return SetPermissionsInternal(*zx::unowned_vmar(reservation.vmar()),
                                CommitPageSize(), address, size, access);
}

// static
bool OS::DiscardSystemPages(AddressSpaceReservation& reservation, void* address,
                            size_t size) {
  DCHECK(reservation.contains(address, size));
  return DiscardSystemPagesInternal(*zx::unowned_vmar(reservation.vmar()),
                                    CommitPageSize(), address, size);
}

// static
bool OS::DecommitPages(AddressSpaceReservation& reservation, void* address,
                       size_t size) {
  DCHECK(reservation.contains(address, size));
  // See comment in OS::DecommitPages.
  return SetPermissions(reservation, address, size,
                        MemoryPermission::kNoAccess) &&
         DiscardSystemPages(reservation, address, size);
}

// static
bool OS::HasLazyCommits() { return true; }

std::vector<OS::SharedLibraryAddress> OS::GetSharedLibraryAddresses() {
  UNREACHABLE();  // TODO(scottmg): Port, https://crbug.com/731217.
}

void OS::SignalCodeMovingGC() {
  UNREACHABLE();  // TODO(scottmg): Port, https://crbug.com/731217.
}

int OS::GetUserTime(uint32_t* secs, uint32_t* usecs) {
  const auto kNanosPerMicrosecond = 1000ULL;
  const auto kMicrosPerSecond = 1000000ULL;

  zx_info_thread_stats_t info = {};
  if (zx::thread::self()->get_info(ZX_INFO_THREAD_STATS, &info, sizeof(info),
                                   nullptr, nullptr) != ZX_OK) {
    return -1;
  }

  // First convert to microseconds, rounding up.
  const uint64_t micros_since_thread_started =
      (info.total_runtime + kNanosPerMicrosecond - 1ULL) / kNanosPerMicrosecond;

  *secs = static_cast<uint32_t>(micros_since_thread_started / kMicrosPerSecond);
  *usecs =
      static_cast<uint32_t>(micros_since_thread_started % kMicrosPerSecond);
  return 0;
}

void OS::AdjustSchedulingParams() {}

std::vector<OS::MemoryRange> OS::GetFreeMemoryRangesWithin(
    OS::Address boundary_start, OS::Address boundary_end, size_t minimum_size,
    size_t alignment) {
  return {};
}

}  // namespace base
}  // namespace v8
