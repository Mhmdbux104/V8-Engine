// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_CONCURRENT_MARKER_H_
#define V8_HEAP_CPPGC_CONCURRENT_MARKER_H_

#include "include/cppgc/platform.h"
#include "src/heap/cppgc/marker.h"
#include "src/heap/cppgc/marking-state.h"
#include "src/heap/cppgc/marking-visitor.h"
#include "src/heap/cppgc/marking-worklists.h"

namespace cppgc {
namespace internal {

class V8_EXPORT_PRIVATE ConcurrentMarker {
 public:
  ConcurrentMarker(HeapBase&, MarkingWorklists&, IncrementalMarkingSchedule&,
                   cppgc::Platform*);
  ~ConcurrentMarker();

  ConcurrentMarker(const ConcurrentMarker&) = delete;
  ConcurrentMarker& operator=(const ConcurrentMarker&) = delete;

  bool MutatorIncrementalStep();

 private:
  void IncreaseMarkingPriorityIfNeeded();

  MarkingWorklists& marking_worklists_;
  IncrementalMarkingSchedule& incremental_marking_schedule_;

  std::unique_ptr<JobHandle> concurrent_marking_handle_{nullptr};

  size_t last_concurrently_marked_bytes_ = 0;
  v8::base::TimeTicks last_concurrently_marked_bytes_update_;
  bool concurrent_marking_priority_increased_{false};
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_CONCURRENT_MARKER_H_
