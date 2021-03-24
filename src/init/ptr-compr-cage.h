// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INIT_PTR_COMPR_CAGE_H_
#define V8_INIT_PTR_COMPR_CAGE_H_

#include <memory>

#include "src/base/bounded-page-allocator.h"
#include "src/base/page-allocator.h"
#include "src/common/globals.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

class V8_EXPORT_PRIVATE PtrComprCage final {
 public:
  // TODO(syg) HERE
  PtrComprCage();

  ~PtrComprCage();

  PtrComprCage(const PtrComprCage&) = delete;
  PtrComprCage& operator=(PtrComprCage&) = delete;

  bool initialized() const { return base_ != kNullAddress; }

  Address base() const { return base_; }

  v8::PageAllocator* page_allocator() const { return page_allocator_; }

  void InitReservation();
  void Reset();

  // Call on process start and exit.
  static void InitializeOncePerProcess();
  static void GlobalTearDown();

  // Returns a reference to the cage shared by the entire process.
  PtrComprCage* GetProcessWideCage();

 private:
  friend class IsolateAllocator;

  Address base_ = kNullAddress;
  v8::PageAllocator* page_allocator_ = nullptr;
  std::unique_ptr<base::BoundedPageAllocator> page_allocator_instance_;
  VirtualMemory reservation_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_INIT_PTR_COMPR_CAGE_H_
