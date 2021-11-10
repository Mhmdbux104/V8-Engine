// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VIRTUAL_MEMORY_SPACE_H_
#define V8_BASE_VIRTUAL_MEMORY_SPACE_H_

#include "include/v8-platform.h"
#include "src/base/base-export.h"
#include "src/base/compiler-specific.h"

namespace v8 {
namespace base {

class V8_BASE_EXPORT VirtualMemorySpace
    : public NON_EXPORTED_BASE(::v8::VirtualMemorySpace) {
 public:
  VirtualMemorySpace();
  ~VirtualMemorySpace() override = default;

  size_t PageSize() override { return page_size_; }

  void* GetBase() override { return nullptr; }
  size_t GetSize() override { return static_cast<size_t>(-1); }

  void SetRandomSeed(int64_t seed) override;

  void* GetRandomPageAddress() override;

  void* AllocatePages(void* hint, size_t size, size_t alignment,
                      PagePermissions access) override;

  bool FreePages(void* address, size_t size) override;

  bool SetPagePermissions(void* address, size_t size,
                          PagePermissions access) override;

  bool CanAllocateSubSpaces() override;

  std::unique_ptr<v8::VirtualMemorySpace> AllocateSubSpace(
      void* hint, size_t size, size_t alignment) override;

  bool ReleasePages(void* address, size_t size, size_t new_size) override;

  bool DiscardSystemPages(void* address, size_t size) override;

  bool DecommitPages(void* address, size_t size) override;

 private:
  const size_t page_size_;
};

}  // namespace base
}  // namespace v8
#endif  // V8_BASE_VIRTUAL_MEMORY_SPACE_H_
