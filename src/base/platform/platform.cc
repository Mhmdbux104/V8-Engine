// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/platform.h"

namespace v8 {
namespace base {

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

}  // namespace base
}  // namespace v8
