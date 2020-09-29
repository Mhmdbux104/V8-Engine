
// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/marking-worklists.h"

namespace cppgc {
namespace internal {

constexpr int MarkingWorklists::kMutatorThreadId;

void MarkingWorklists::ClearForTesting() {
  marking_worklist_.Clear();
  not_fully_constructed_worklist_.Clear();
  previously_not_fully_constructed_worklist_.Clear();
  write_barrier_worklist_.Clear();
  weak_callback_worklist_.Clear();
  externally_marked_in_construction_objects_.Clear();
}

void MarkingWorklists::ExternallyMarkedInConstructionObjects::
    MarkInConstructionObject(const HeapObjectHeader* object) {
  v8::base::MutexGuard guard(&lock_);
  objects_.insert(object);
}

bool MarkingWorklists::ExternallyMarkedInConstructionObjects::
    IsInConstructionObjectMarked(const HeapObjectHeader* object) {
  v8::base::MutexGuard guard(&lock_);
  return objects_.find(object) != objects_.end();
}

void MarkingWorklists::ExternallyMarkedInConstructionObjects::Clear() {
  v8::base::MutexGuard guard(&lock_);
  objects_.clear();
}

bool MarkingWorklists::ExternallyMarkedInConstructionObjects::IsEmpty() {
  v8::base::MutexGuard guard(&lock_);
  return objects_.empty();
}

}  // namespace internal
}  // namespace cppgc
