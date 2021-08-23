// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/platform.h"

#include "src/base/lazy-instance.h"
#include "src/base/logging.h"
#include "src/base/platform/platform.h"
#include "src/heap/cppgc/gc-info-table.h"
#include "src/heap/cppgc/platform.h"

namespace cppgc {
namespace internal {
namespace {
PageAllocator* g_page_allocator = nullptr;
}  // namespace

void Abort() { v8::base::OS::Abort(); }

void DefaultFatalOutOfMemory(const std::string& reason,
                             const SourceLocation& loc, HeapBase* heap) {
#ifdef DEBUG
  V8_Fatal(loc.FileName(), static_cast<int>(loc.Line()),
           "Oilpan: Out of memory (%s)", reason.c_str());
#else   // !DEBUG
  V8_Fatal("Oilpan: Out of memory");
#endif  // !DEBUG
}

void OOMAwarePageAllocator::FatalOutOfMemory(const std::string& reason,
                                             const SourceLocation& loc) {
  if (oom_handler_) {
    (*oom_handler_)(reason, loc, heap_);
    FATAL("Custom out of memory handler should not have returned");
  }
  DefaultFatalOutOfMemory(reason, loc, heap_);
}

size_t OOMAwarePageAllocator::AllocatePageSize() {
  return original_allocator_.AllocatePageSize();
}

size_t OOMAwarePageAllocator::CommitPageSize() {
  return original_allocator_.CommitPageSize();
}

void OOMAwarePageAllocator::SetRandomMmapSeed(int64_t seed) {
  original_allocator_.SetRandomMmapSeed(seed);
}

void* OOMAwarePageAllocator::GetRandomMmapAddr() {
  return original_allocator_.GetRandomMmapAddr();
}

void* OOMAwarePageAllocator::AllocatePages(void* hint, size_t size,
                                           size_t alignment,
                                           Permission access) {
  return original_allocator_.AllocatePages(hint, size, alignment, access);
}

bool OOMAwarePageAllocator::FreePages(void* address, size_t size) {
  return original_allocator_.FreePages(address, size);
}

bool OOMAwarePageAllocator::ReleasePages(void* address, size_t size,
                                         size_t new_size) {
  return original_allocator_.ReleasePages(address, size, new_size);
}

bool OOMAwarePageAllocator::SetPermissions(void* address, size_t size,
                                           Permission access) {
  return original_allocator_.SetPermissions(address, size, access);
}

bool OOMAwarePageAllocator::DiscardSystemPages(void* address, size_t size) {
  return original_allocator_.DiscardSystemPages(address, size);
}

bool OOMAwarePageAllocator::ReserveForSharedMemoryMapping(void* address,
                                                          size_t size) {
  return original_allocator_.ReserveForSharedMemoryMapping(address, size);
}

bool OOMAwarePageAllocator::DecommitPages(void* address, size_t size) {
  return original_allocator_.DecommitPages(address, size);
}

}  // namespace internal

TracingController* Platform::GetTracingController() {
  static v8::base::LeakyObject<TracingController> tracing_controller;
  return tracing_controller.get();
}

void InitializeProcess(PageAllocator* page_allocator) {
  CHECK(!internal::g_page_allocator);
  internal::GlobalGCInfoTable::Initialize(page_allocator);
  internal::g_page_allocator = page_allocator;
}

void ShutdownProcess() { internal::g_page_allocator = nullptr; }

}  // namespace cppgc
