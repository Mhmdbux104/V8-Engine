// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/array-buffer-collector.h"

#include "src/heap/array-buffer-tracker.h"
#include "src/heap/heap-inl.h"

namespace v8 {
namespace internal {

void ArrayBufferCollector::TearDown() { FreeAllocations(); }

void ArrayBufferCollector::FreeInBackground(
    std::vector<ArrayBufferAllocation>* allocations) {
  base::LockGuard<base::Mutex> guard(&allocations_mutex_);
  allocations_.push_back(allocations);
}

void ArrayBufferCollector::FreeAllocations() {
  base::LockGuard<base::Mutex> guard(&allocations_mutex_);
  for (std::vector<ArrayBufferAllocation>* allocations : allocations_) {
    for (auto alloc : *allocations) {
      ArrayBufferTracker::FreeAllocation(heap_->isolate(), alloc);
    }
    delete allocations;
  }
  allocations_.clear();
}

}  // namespace internal
}  // namespace v8
