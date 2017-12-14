// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_MEMORY_MANAGER_H_
#define V8_LIBPLATFORM_DEFAULT_MEMORY_MANAGER_H_

#include <queue>

#include "include/libplatform/libplatform.h"
#include "include/v8-platform.h"
#include "src/base/compiler-specific.h"

namespace v8 {
namespace platform {

class V8_PLATFORM_EXPORT DefaultMemoryManager
    : public NON_EXPORTED_BASE(MemoryManager) {
 public:
  virtual ~DefaultMemoryManager() = default;

  size_t AllocatePageSize() override;

  size_t CommitPageSize() override;

  void* GetRandomMmapAddr() override;

  void* AllocatePages(void* address, size_t size, size_t alignment,
                      MemoryManager::Permission access) override;

  bool FreePages(void* address, size_t size) override;

  bool ReleasePages(void* address, size_t size, size_t new_size) override;

  bool SetPermissions(void* address, size_t size,
                      MemoryManager::Permission access) override;

  bool OnCriticalMemoryPressure(size_t length) override;
};

}  // namespace platform
}  // namespace v8
#endif  // V8_LIBPLATFORM_DEFAULT_MEMORY_MANAGER_H_
