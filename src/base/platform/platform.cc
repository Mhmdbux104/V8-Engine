// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/platform.h"

#if V8_OS_POSIX

#include <errno.h>
#include <sys/mman.h>

#if V8_OS_MACOSX
#include <mach/mach.h>
#endif

#if defined(LEAK_SANITIZER)
#include <sanitizer/lsan_interface.h>
#endif

#ifndef MADV_FREE
#define MADV_FREE MADV_DONTNEED
#endif

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif
#endif  // V8_OS_POSIX

namespace v8 {
namespace base {

namespace {

#if V8_OS_POSIX && !V8_OS_CYGWIN
#if V8_OS_MACOSX
// kMmapFd is used to pass vm_alloc flags to tag the region with the user
// defined tag 255 This helps identify V8-allocated regions in memory analysis
// tools like vmmap(1).
const int kMmapFd = VM_MAKE_TAG(255);
#else
const int kMmapFd = -1;
#endif  // V8_OS_MACOSX

int GetProtectionFromMemoryPermission(OS::MemoryPermission access) {
  switch (access) {
    case OS::MemoryPermission::kNoAccess:
      return PROT_NONE;
    case OS::MemoryPermission::kReadWrite:
      return PROT_READ | PROT_WRITE;
    case OS::MemoryPermission::kReadWriteExecute:
      return PROT_READ | PROT_WRITE | PROT_EXEC;
  }
  UNREACHABLE();
}

#else  // V8_OS_WIN || V8_OS_CYGWIN
static void* RandomizedVirtualAlloc(size_t size, int action, int protection,
                                    void* hint) {
  LPVOID base = NULL;
  static BOOL use_aslr = -1;
#if V8_OS_WIN && V8_HOST_ARCH_32_BIT
  // Don't bother randomizing on 32-bit Windows, because they lack the room and
  // don't have viable ASLR anyway.
  if (use_aslr == -1 && !IsWow64Process(GetCurrentProcess(), &use_aslr))
    use_aslr = FALSE;
#else
  use_aslr = TRUE;
#endif

  if (use_aslr &&
      (protection == PAGE_EXECUTE_READWRITE || protection == PAGE_NOACCESS)) {
    // For executable pages try and randomize the allocation address
    base = VirtualAlloc(hint, size, action, protection);
  }

  // Otherwise, let the OS find an address to use.
  if (base == NULL) base = VirtualAlloc(NULL, size, action, protection);

  return base;
}

#endif  // V8_OS_WIN || V8_OS_CYGWIN

}  // namespace

// static
void* OS::Allocate(const size_t requested, size_t* allocated,
                   bool is_executable, void* hint) {
  return Allocate(requested, allocated,
                  is_executable ? OS::MemoryPermission::kReadWriteExecute
                                : OS::MemoryPermission::kReadWrite,
                  hint);
}

VirtualMemory::VirtualMemory() : address_(NULL), size_(0) {}

VirtualMemory::VirtualMemory(size_t size, void* hint)
    : address_(ReserveRegion(size, hint)), size_(size) {}

VirtualMemory::~VirtualMemory() {
  if (IsReserved()) {
    bool result = ReleaseRegion(address(), size());
    DCHECK(result);
    USE(result);
  }
}

void VirtualMemory::Reset() {
  address_ = NULL;
  size_ = 0;
}

bool VirtualMemory::Commit(void* address, size_t size, bool is_executable) {
#if V8_OS_LINUX
  CHECK(InVM(address, size));
#endif
  return CommitRegion(address, size, is_executable);
}

bool VirtualMemory::Uncommit(void* address, size_t size) {
  DCHECK(IsReserved());
#if V8_OS_LINUX
  CHECK(InVM(address, size));
#endif
  return UncommitRegion(address, size);
}

bool VirtualMemory::Guard(void* address) {
#if V8_OS_LINUX
  CHECK(InVM(address, OS::CommitPageSize()));
#endif
  return OS::Guard(address, OS::CommitPageSize());
}

void VirtualMemory::Release() {
  DCHECK(IsReserved());
  // Notice: Order is important here. The VirtualMemory object might live
  // inside the allocated region.
  void* address = address_;
  size_t size = size_;
  CHECK(InVM(address, size));
  Reset();
  bool result = ReleaseRegion(address, size);
  USE(result);
  DCHECK(result);
}

size_t VirtualMemory::ReleasePartial(void* free_start) {
  DCHECK(IsReserved());
  // Notice: Order is important here. The VirtualMemory object might live
  // inside the allocated region.
  const size_t size = size_ - (reinterpret_cast<size_t>(free_start) -
                               reinterpret_cast<size_t>(address_));
  CHECK(InVM(free_start, size));
  DCHECK_LT(address_, free_start);
  DCHECK_LT(free_start, reinterpret_cast<void*>(
                            reinterpret_cast<size_t>(address_) + size_));
  const bool result = ReleasePartialRegion(address_, size_, free_start, size);
  USE(result);
  DCHECK(result);
  size_ -= size;
  return size;
}

void VirtualMemory::TakeControl(VirtualMemory* from) {
  DCHECK(!IsReserved());
  address_ = from->address_;
  size_ = from->size_;
  from->Reset();
}

#if V8_OS_POSIX
#if !V8_OS_FUCHSIA
void* OS::Allocate(const size_t requested, size_t* allocated,
                   OS::MemoryPermission access, void* hint) {
  const size_t msize = RoundUp(requested, AllocateAlignment());
  int prot = GetProtectionFromMemoryPermission(access);
  void* mbase = mmap(hint, msize, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (mbase == MAP_FAILED) return NULL;
  *allocated = msize;
  return mbase;
}
#endif  // !V8_OS_FUCHSIA
#else   // V8_OS_WIN
void* OS::Allocate(const size_t requested, size_t* allocated,
                   OS::MemoryPermission access, void* hint) {
  // VirtualAlloc rounds allocated size to page size automatically.
  size_t msize = RoundUp(requested, static_cast<int>(GetPageSize()));

  // Windows XP SP2 allows Data Excution Prevention (DEP).
  int prot = PAGE_NOACCESS;
  switch (access) {
    case OS::MemoryPermission::kNoAccess: {
      prot = PAGE_NOACCESS;
      break;
    }
    case OS::MemoryPermission::kReadWrite: {
      prot = PAGE_READWRITE;
      break;
    }
    case OS::MemoryPermission::kReadWriteExecute: {
      prot = PAGE_EXECUTE_READWRITE;
      break;
    }
  }

  LPVOID mbase =
      RandomizedVirtualAlloc(msize, MEM_COMMIT | MEM_RESERVE, prot, hint);

  if (mbase == NULL) return NULL;

  DCHECK((reinterpret_cast<uintptr_t>(mbase) % OS::AllocateAlignment()) == 0);

  *allocated = msize;
  return mbase;
}

#endif  // V8_OS_WIN

#if V8_OS_POSIX && !V8_OS_CYGWIN
#if !V8_OS_FUCHSIA
VirtualMemory::VirtualMemory(size_t size, size_t alignment, void* hint)
    : address_(NULL), size_(0) {
  DCHECK((alignment % OS::AllocateAlignment()) == 0);
  hint = AlignedAddress(hint, alignment);
  size_t request_size =
      RoundUp(size + alignment, static_cast<intptr_t>(OS::AllocateAlignment()));
  int map_flags = MAP_PRIVATE | MAP_ANONYMOUS;
#if !V8_OS_AIX && !V8_OS_FREEBSD && !V8_OS_QNX
  map_flags |= MAP_NORESERVE;
#endif
#if V8_OS_QNX
  map_flags |= MAP_LAZY;
#endif  // V8_OS_QNX
  void* reservation =
      mmap(hint, request_size, PROT_NONE, map_flags, kMmapFd, 0);
  if (reservation == MAP_FAILED) return;

  uint8_t* base = static_cast<uint8_t*>(reservation);
  uint8_t* aligned_base = RoundUp(base, alignment);
  DCHECK_LE(base, aligned_base);

  // Unmap extra memory reserved before and after the desired block.
  if (aligned_base != base) {
    size_t prefix_size = static_cast<size_t>(aligned_base - base);
    OS::Free(base, prefix_size);
    request_size -= prefix_size;
  }

  size_t aligned_size = RoundUp(size, OS::AllocateAlignment());
  DCHECK_LE(aligned_size, request_size);

  if (aligned_size != request_size) {
    size_t suffix_size = request_size - aligned_size;
    OS::Free(aligned_base + aligned_size, suffix_size);
    request_size -= suffix_size;
  }

  DCHECK(aligned_size == request_size);

  address_ = static_cast<void*>(aligned_base);
  size_ = aligned_size;
#if defined(LEAK_SANITIZER)
  __lsan_register_root_region(address_, size_);
#endif
}

void* VirtualMemory::ReserveRegion(size_t size, void* hint) {
  int map_flags = MAP_PRIVATE | MAP_ANONYMOUS;
#if !V8_OS_AIX && !V8_OS_FREEBSD && !V8_OS_QNX
  map_flags |= MAP_NORESERVE;
#endif
#if V8_OS_QNX
  map_flags |= MAP_LAZY;
#endif  // V8_OS_QNX
  void* result = mmap(hint, size, PROT_NONE, map_flags, kMmapFd, 0);
  if (result == MAP_FAILED) return NULL;

#if defined(LEAK_SANITIZER)
  __lsan_register_root_region(result, size);
#endif
  return result;
}

bool VirtualMemory::CommitRegion(void* address, size_t size,
                                 bool is_executable) {
  int prot = PROT_READ | PROT_WRITE | (is_executable ? PROT_EXEC : 0);
#if !V8_OS_AIX
  if (MAP_FAILED == mmap(address, size, prot,
                         MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, kMmapFd, 0)) {
    return false;
  }
#else
  if (mprotect(base, size, prot) == -1) return false;
#endif  // !V8_OS_AIX
  return true;
}

bool VirtualMemory::UncommitRegion(void* address, size_t size) {
#if !V8_OS_AIX
  int map_flags = MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED;
#if !V8_OS_FREEBSD && !V8_OS_QNX
  map_flags |= MAP_NORESERVE;
#endif  // !V8_OS_FREEBSD
#if V8_OS_QNX
  map_flags |= MAP_LAZY;
#endif  // V8_OS_QNX
  return mmap(address, size, PROT_NONE, map_flags, kMmapFd, 0) != MAP_FAILED;
#else   // V8_OS_AIX
  return mprotect(base, size, PROT_NONE) != -1;
#endif  // V8_OS_AIX
}

bool VirtualMemory::ReleasePartialRegion(void* address, size_t size,
                                         void* free_start, size_t free_size) {
#if defined(LEAK_SANITIZER)
  __lsan_unregister_root_region(address, size);
  __lsan_register_root_region(address, size - free_size);
#endif
  return munmap(free_start, free_size) == 0;
}

bool VirtualMemory::ReleaseRegion(void* address, size_t size) {
#if defined(LEAK_SANITIZER)
  __lsan_unregister_root_region(address, size);
#endif
  return munmap(address, size) == 0;
}

bool VirtualMemory::HasLazyCommits() {
#if V8_OS_AIX || V8_OS_LINUX || V8_OS_MACOSX
  return true;
#else
  // TODO(all) Implement for other platforms.
  return false;
#endif
}
#endif  // !V8_OS_FUCHSIA

#else   // V8_OS_WIN || V8_OS_CYGWIN
VirtualMemory::VirtualMemory(size_t size, size_t alignment, void* hint)
    : address_(NULL), size_(0) {
  DCHECK((alignment % OS::AllocateAlignment()) == 0);
  hint = AlignedAddress(hint, alignment);
  size_t request_size =
      RoundUp(size + alignment, static_cast<intptr_t>(OS::AllocateAlignment()));
  void* address = ReserveRegion(request_size, hint);
  if (address == NULL) return;
  uint8_t* base = RoundUp(static_cast<uint8_t*>(address), alignment);
  // Try reducing the size by freeing and then reallocating a specific area.
  bool result = ReleaseRegion(address, request_size);
  USE(result);
  DCHECK(result);
  address = VirtualAlloc(base, size, MEM_RESERVE, PAGE_NOACCESS);
  if (address != NULL) {
    request_size = size;
    DCHECK(base == static_cast<uint8_t*>(address));
  } else {
    // Resizing failed, just go with a bigger area.
    address = ReserveRegion(request_size, hint);
    if (address == NULL) return;
  }
  address_ = address;
  size_ = request_size;
}

void* VirtualMemory::ReserveRegion(size_t size, void* hint) {
  return RandomizedVirtualAlloc(size, MEM_RESERVE, PAGE_NOACCESS, hint);
}

bool VirtualMemory::CommitRegion(void* base, size_t size, bool is_executable) {
  int prot = is_executable ? PAGE_EXECUTE_READWRITE : PAGE_READWRITE;
  if (NULL == VirtualAlloc(base, size, MEM_COMMIT, prot)) {
    return false;
  }
  return true;
}

bool VirtualMemory::UncommitRegion(void* base, size_t size) {
  return VirtualFree(base, size, MEM_DECOMMIT) != 0;
}

bool VirtualMemory::ReleasePartialRegion(void* base, size_t size,
                                         void* free_start, size_t free_size) {
  return VirtualFree(free_start, free_size, MEM_DECOMMIT) != 0;
}

bool VirtualMemory::ReleaseRegion(void* base, size_t size) {
  return VirtualFree(base, 0, MEM_RELEASE) != 0;
}

bool VirtualMemory::HasLazyCommits() {
  // TODO(all): implement for the platform.
  return false;
}
#endif  // V8_OS_WIN || V8_OS_CYGWIN

}  // namespace base
}  // namespace v8
