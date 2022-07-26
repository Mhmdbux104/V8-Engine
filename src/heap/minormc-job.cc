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

class MinorMCJob::Task : public CancelableTask {
 public:
  Task(Isolate* isolate, MinorMCJob* job)
      : CancelableTask(isolate), isolate_(isolate) {}

  // CancelableTask overrides.
  void RunInternal() override;

  Isolate* isolate() const { return isolate_; }

 private:
  Isolate* const isolate_;
};

size_t MinorMCJob::YoungGenerationTaskTriggerSize(Heap* heap) {
  return heap->new_space()->Capacity() * FLAG_minor_mc_task_trigger / 100;
}

bool MinorMCJob::YoungGenerationSizeTaskTriggerReached(Heap* heap) {
  return heap->new_space()->Size() >= YoungGenerationTaskTriggerSize(heap);
}

void MinorMCJob::ScheduleTaskIfNeeded(Heap* heap) {
  if (!heap->IsTearingDown() && YoungGenerationSizeTaskTriggerReached(heap) &&
      FLAG_minor_mc) {  // TODO: Need FLAG_minor_mc?
    heap->isolate()->PrintWithTimestamp(
        "MinorMCJob::ScheduleTaskIfNeeded -- FLAG_minor_mc\n");
  }
}

void MinorMCJob::Task::RunInternal() {
  VMState<GC> state(isolate());
  TRACE_EVENT_CALL_STATS_SCOPED(isolate(), "v8", "V8.Task");

  if (MinorMCJob::YoungGenerationSizeTaskTriggerReached(isolate()->heap())) {
    isolate()->heap()->CollectGarbage(NEW_SPACE,
                                      GarbageCollectionReason::kTask);
  }
}

}  // namespace internal
}  // namespace v8
