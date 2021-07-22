// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/init/vm-cage.h"

#include "include/v8-internal.h"
#include "src/base/bounded-page-allocator.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

#ifdef V8_VIRTUAL_MEMORY_CAGE

Address ProcessWideVirtualMemoryCage::base_ = kNullAddress;
size_t ProcessWideVirtualMemoryCage::size_ = 0;
bool ProcessWideVirtualMemoryCage::initialized_ = false;
bool ProcessWideVirtualMemoryCage::disabled_ = false;
v8::PageAllocator* ProcessWideVirtualMemoryCage::data_cage_page_allocator_ =
    nullptr;

bool ProcessWideVirtualMemoryCage::Initialize() {
  CHECK(!initialized_);
  CHECK(!disabled_);

  PageAllocator* allocator = GetPlatformPageAllocator();
  base_ = reinterpret_cast<Address>(allocator->AllocatePages(
      nullptr, kVirtualMemoryCageTotalSize, kVirtualMemoryCageAlignment,
      PageAllocator::kNoAccess));
  if (!base_) return false;

  size_ = kVirtualMemoryCageTotalSize;

  data_cage_page_allocator_ = new base::BoundedPageAllocator(
      allocator, DataCageBase(), DataCageSize(), allocator->AllocatePageSize());

  initialized_ = true;

  return true;
}

void ProcessWideVirtualMemoryCage::TearDown() {
  if (initialized_) {
    delete data_cage_page_allocator_;
    data_cage_page_allocator_ = nullptr;
    CHECK(GetPlatformPageAllocator()->FreePages(reinterpret_cast<void*>(base_),
                                                size_));
    base_ = kNullAddress;
    size_ = 0;
    initialized_ = false;
  }
}

#endif

}  // namespace internal
}  // namespace v8
