// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/default-memory-manager.h"

#include "src/base/platform/platform.h"
#include "src/libplatform/default-platform.h"

namespace v8 {
namespace platform {

#define STATIC_ASSERT_ENUM(a, b)                            \
  static_assert(static_cast<int>(a) == static_cast<int>(b), \
                "mismatching enum: " #a)

STATIC_ASSERT_ENUM(MemoryManager::kNoAccess,
                   base::OS::MemoryPermission::kNoAccess);
STATIC_ASSERT_ENUM(MemoryManager::kReadWrite,
                   base::OS::MemoryPermission::kReadWrite);
STATIC_ASSERT_ENUM(MemoryManager::kReadWriteExecute,
                   base::OS::MemoryPermission::kReadWriteExecute);
STATIC_ASSERT_ENUM(MemoryManager::kReadExecute,
                   base::OS::MemoryPermission::kReadExecute);

#undef STATIC_ASSERT_ENUM

size_t DefaultMemoryManager::AllocatePageSize() {
  return base::OS::AllocatePageSize();
}

size_t DefaultMemoryManager::CommitPageSize() {
  return base::OS::CommitPageSize();
}

void* DefaultMemoryManager::GetRandomMmapAddr() {
  return base::OS::GetRandomMmapAddr();
}

void* DefaultMemoryManager::AllocatePages(void* address, size_t size,
                                          size_t alignment,
                                          MemoryManager::Permission access) {
  return base::OS::Allocate(address, size, alignment,
                            static_cast<base::OS::MemoryPermission>(access));
}

bool DefaultMemoryManager::FreePages(void* address, size_t size) {
  return base::OS::Free(address, size);
}

bool DefaultMemoryManager::ReleasePages(void* address, size_t size,
                                        size_t new_size) {
  DCHECK_LT(new_size, size);
  return base::OS::Release(reinterpret_cast<uint8_t*>(address) + new_size,
                           size - new_size);
}

bool DefaultMemoryManager::SetPermissions(void* address, size_t size,
                                          MemoryManager::Permission access) {
  return base::OS::SetPermissions(
      address, size, static_cast<base::OS::MemoryPermission>(access));
}

bool DefaultMemoryManager::OnCriticalMemoryPressure(size_t length) {
  return false;
}

}  // namespace platform
}  // namespace v8
