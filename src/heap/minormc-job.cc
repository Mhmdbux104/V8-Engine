// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/minormc-job.h"

#include "src/base/platform/time.h"
#include "src/execution/isolate.h"
#include "src/execution/vm-state-inl.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap.h"
#include "src/init/v8.h"

namespace v8 {
namespace internal {

size_t MinorMCJob::YoungGenerationTaskTriggerSize(Heap* heap) {
  return heap->new_space()->Capacity() * FLAG_minor_mc_task_trigger / 100;
}

bool MinorMCJob::YoungGenerationSizeTaskTriggerReached(Heap* heap) {
  return heap->new_space()->Size() >= YoungGenerationTaskTriggerSize(heap);
}

void MinorMCJob::ScheduleTaskIfNeeded(Heap* heap) {
  if (V8_LIKELY(FLAG_incremental_marking) && V8_LIKELY(!FLAG_gc_global) &&
      V8_LIKELY(!FLAG_expose_gc) && FLAG_minor_mc && FLAG_separate_gc_phases &&
      !heap->IsTearingDown() && YoungGenerationSizeTaskTriggerReached(heap) &&
      !heap->incremental_marking()->IsMarking()) {
    heap->isolate()->PrintWithTimestamp(
        "MinorMCJob::ScheduleTaskIfNeeded -- FLAG_minor_mc\n");
    if (heap->incremental_marking()->CanBeStarted()) {
      heap->StartIncrementalMarking(
          Heap::kNoGCFlags, GarbageCollectionReason::kTask, kNoGCCallbackFlags,
          GarbageCollector::MINOR_MARK_COMPACTOR);
    }
  }
}

}  // namespace internal
}  // namespace v8
