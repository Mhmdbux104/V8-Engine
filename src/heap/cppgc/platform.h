// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PLATFORM_H_
#define V8_HEAP_CPPGC_PLATFORM_H_

#include <string>

#include "include/cppgc/platform.h"
#include "include/cppgc/source-location.h"
#include "src/base/macros.h"

namespace cppgc {
namespace internal {

class HeapBase;

using FatalOutOfMemoryHandler = void(const std::string&, const SourceLocation&,
                                     HeapBase*);

[[noreturn]] void DefaultFatalOutOfMemory(
    const std::string& reason = std::string(),
    const SourceLocation& loc = SourceLocation::Current(),
    HeapBase* heap = nullptr);

class V8_EXPORT_PRIVATE OOMAwarePageAllocator : public PageAllocator {
 public:
  explicit OOMAwarePageAllocator(PageAllocator& original_allocator)
      : original_allocator_(original_allocator) {}
  OOMAwarePageAllocator(PageAllocator& original_allocator, HeapBase& heap)
      : original_allocator_(original_allocator), heap_(&heap) {}
  ~OOMAwarePageAllocator() override = default;

  [[noreturn]] void FatalOutOfMemory(
      const std::string& reason = std::string(),
      const SourceLocation& loc = SourceLocation::Current());

  FatalOutOfMemoryHandler* oom_handler() const { return oom_handler_; }
  void set_oom_handler(FatalOutOfMemoryHandler* oom_handler) {
    oom_handler_ = oom_handler;
  }

  // PageAllocator interface.
  size_t AllocatePageSize() override;
  size_t CommitPageSize() override;
  void SetRandomMmapSeed(int64_t) override;
  void* GetRandomMmapAddr() override;
  void* AllocatePages(void*, size_t, size_t, Permission) override;
  bool FreePages(void*, size_t) override;
  bool ReleasePages(void*, size_t, size_t) override;
  bool SetPermissions(void*, size_t, Permission) override;
  bool DiscardSystemPages(void*, size_t) override;
  bool ReserveForSharedMemoryMapping(void*, size_t) override;
  bool DecommitPages(void*, size_t) override;

 private:
  PageAllocator& original_allocator_;
  FatalOutOfMemoryHandler* oom_handler_ = nullptr;
  HeapBase* heap_ = nullptr;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_PLATFORM_H_
