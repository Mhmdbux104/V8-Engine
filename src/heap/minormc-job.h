// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MINORMC_JOB_H_
#define V8_HEAP_MINORMC_JOB_H_

#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

class Heap;
class Isolate;

class MinorMCJob {
 public:
  MinorMCJob() V8_NOEXCEPT = default;

  void ScheduleTaskIfNeeded(Heap* heap);

  static size_t YoungGenerationTaskTriggerSize(Heap* heap);

 private:
  class Task;

  static bool YoungGenerationSizeTaskTriggerReached(Heap* heap);
};
}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MINORMC_JOB_H_
