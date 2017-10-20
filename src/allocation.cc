// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/allocation.h"

#include <stdlib.h>  // For free, malloc.
#include "src/base/bits.h"
#include "src/base/logging.h"
#include "src/base/platform/platform.h"
#include "src/flags.h"
#include "src/utils.h"
#include "src/v8.h"

#if V8_LIBC_BIONIC
#include <malloc.h>  // NOLINT
#endif

#if defined(LEAK_SANITIZER)
#include <sanitizer/lsan_interface.h>
#endif

namespace v8 {
namespace internal {

namespace {

void* AlignedAllocInternal(size_t size, size_t alignment) {
  void* ptr;
#if V8_OS_WIN
  ptr = _aligned_malloc(size, alignment);
#elif V8_LIBC_BIONIC
  // posix_memalign is not exposed in some Android versions, so we fall back to
  // memalign. See http://code.google.com/p/android/issues/detail?id=35391.
  ptr = memalign(alignment, size);
#else
  if (posix_memalign(&ptr, alignment, size)) ptr = nullptr;
#endif
  return ptr;
}

}  // namespace

void* GetRandomMmapAddr() {
  // Use the V8 implementation if a repeatable sequence is desired.
  if (FLAG_random_seed != 0) {
    return base::OS::GetRandomMmapAddr();
  }
  return V8::GetCurrentPlatform()->GetMemoryManager()->GetRandomMmapAddr();
}

void* Malloced::New(size_t size) {
  void* result = malloc(size);
  if (result == nullptr) {
    // TODO(bbudge) Remove null tests when Chromium implements GetMemoryManager.
    MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
    if (manager != nullptr) {
      manager->OnCriticalMemoryPressure();
      result = malloc(size);
    }
    if (result == nullptr) {
      V8::FatalProcessOutOfMemory("Malloced operator new");
    }
  }
  return result;
}


void Malloced::Delete(void* p) {
  free(p);
}


char* StrDup(const char* str) {
  int length = StrLength(str);
  char* result = NewArray<char>(length + 1);
  MemCopy(result, str, length);
  result[length] = '\0';
  return result;
}


char* StrNDup(const char* str, int n) {
  int length = StrLength(str);
  if (n < length) length = n;
  char* result = NewArray<char>(length + 1);
  MemCopy(result, str, length);
  result[length] = '\0';
  return result;
}


void* AlignedAlloc(size_t size, size_t alignment) {
  DCHECK_LE(V8_ALIGNOF(void*), alignment);
  DCHECK(base::bits::IsPowerOfTwo(alignment));
  void* ptr = AlignedAllocInternal(size, alignment);
  if (ptr == nullptr) {
    MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
    if (manager != nullptr) {
      manager->OnCriticalMemoryPressure();
      ptr = AlignedAllocInternal(size, alignment);
    }
    if (ptr == nullptr) {
      V8::FatalProcessOutOfMemory("AlignedAlloc");
    }
  }
  return ptr;
}


void AlignedFree(void *ptr) {
#if V8_OS_WIN
  _aligned_free(ptr);
#elif V8_LIBC_BIONIC
  // Using free is not correct in general, but for V8_LIBC_BIONIC it is.
  free(ptr);
#else
  free(ptr);
#endif
}

VirtualMemory::VirtualMemory() : address_(nullptr), size_(0) {}

VirtualMemory::VirtualMemory(size_t size, void* hint)
    : address_(nullptr), size_(size) {
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    address_ = manager->Alloc(hint, size, manager->AllocatePageSize(),
                              MemoryManager::Permissions::kNoAccess);
  } else {
    address_ = base::OS::ReserveAlignedRegion(
        size, base::OS::AllocateAlignment(), hint, &size_);
  }
#if defined(LEAK_SANITIZER)
  __lsan_register_root_region(address_, size_);
#endif
}

VirtualMemory::VirtualMemory(size_t size, size_t alignment, void* hint)
    : address_(nullptr), size_(0) {
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    address_ = manager->Alloc(hint, size, alignment,
                              MemoryManager::Permissions::kNoAccess);
    size_ = size;
  } else {
    address_ = base::OS::ReserveAlignedRegion(size, alignment, hint, &size_);
  }
#if defined(LEAK_SANITIZER)
  __lsan_register_root_region(address_, size_);
#endif
}

VirtualMemory::~VirtualMemory() {
  if (IsReserved()) {
    Release();
  }
}

void VirtualMemory::Reset() {
  address_ = nullptr;
  size_ = 0;
}

bool VirtualMemory::Commit(void* address, size_t size, bool is_executable) {
  CHECK(InVM(address, size));
  bool result;
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    MemoryManager::Permissions permissions =
        is_executable ? MemoryManager::Permissions::kReadWriteExecute
                      : MemoryManager::Permissions::kReadWrite;
    result = manager->Recommit(address, size, permissions);
  } else {
    result = base::OS::CommitRegion(address, size, is_executable);
  }
  return result;
}

bool VirtualMemory::Uncommit(void* address, size_t size) {
  CHECK(InVM(address, size));
  bool result;
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    result = manager->Decommit(address, size);
  } else {
    result = base::OS::UncommitRegion(address, size);
  }
  return result;
}

bool VirtualMemory::Guard(void* address) {
  bool result;
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    size_t size = manager->CommitPageSize();
    CHECK(InVM(address, size));
    result = manager->SetPermissions(address, size,
                                     MemoryManager::Permissions::kNoAccess);
  } else {
    size_t size = base::OS::CommitPageSize();
    CHECK(InVM(address, size));
    base::OS::Guard(address, size);
    result = true;
  }
  return result;
}

void VirtualMemory::Release() {
  DCHECK(IsReserved());
  // Notice: Order is important here. The VirtualMemory object might live
  // inside the allocated region.
  void* address = address_;
  size_t size = size_;
  CHECK(InVM(address, size));
  Reset();
  bool result;
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    manager->Free(address, size);
    result = true;
  } else {
    result = base::OS::ReleaseRegion(address, size);
  }
  DCHECK(result);
  USE(result);
}

size_t VirtualMemory::ReleasePartial(void* free_start) {
  DCHECK(IsReserved());
  // Notice: Order is important here. The VirtualMemory object might live
  // inside the allocated region.
  const size_t free_size = size_ - (reinterpret_cast<size_t>(free_start) -
                                    reinterpret_cast<size_t>(address_));
  CHECK(InVM(free_start, free_size));
  DCHECK_LT(address_, free_start);
  DCHECK_LT(free_start, reinterpret_cast<void*>(
                            reinterpret_cast<size_t>(address_) + size_));
#if defined(LEAK_SANITIZER)
  __lsan_unregister_root_region(address_, size_);
  __lsan_register_root_region(address_, size_ - free_size);
#endif
  bool result;
  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    result = manager->Decommit(free_start, free_size);
  } else {
    result = base::OS::ReleasePartialRegion(free_start, free_size);
  }
  DCHECK(result);
  USE(result);
  size_ -= free_size;
  return free_size;
}

void VirtualMemory::TakeControl(VirtualMemory* from) {
  DCHECK(!IsReserved());
  address_ = from->address_;
  size_ = from->size_;
  from->Reset();
}

bool AllocVirtualMemory(size_t size, void* hint, VirtualMemory* result) {
  VirtualMemory first_try(size, hint);
  if (first_try.IsReserved()) {
    result->TakeControl(&first_try);
    return true;
  }

  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    manager->OnCriticalMemoryPressure();
    VirtualMemory second_try(size, hint);
    result->TakeControl(&second_try);
  }
  return result->IsReserved();
}

bool AlignedAllocVirtualMemory(size_t size, size_t alignment, void* hint,
                               VirtualMemory* result) {
  VirtualMemory first_try(size, alignment, hint);
  if (first_try.IsReserved()) {
    result->TakeControl(&first_try);
    return true;
  }

  MemoryManager* manager = V8::GetCurrentPlatform()->GetMemoryManager();
  if (manager != nullptr) {
    manager->OnCriticalMemoryPressure();
    VirtualMemory second_try(size, alignment, hint);
    result->TakeControl(&second_try);
  }
  return result->IsReserved();
}

}  // namespace internal
}  // namespace v8
