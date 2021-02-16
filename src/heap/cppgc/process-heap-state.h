// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_
#define V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_

#include "include/cppgc/internal/process-heap-state.h"
#include "src/base/platform/mutex.h"

namespace cppgc {
namespace internal {

extern v8::base::LazyMutex g_process_mutex;

class ProcessHeapStateUpdater {
 public:
  // For cppgc::internal::ProcessHeapState
  static void EnterIncrementalOrConcurrentMarking() {
    ProcessHeapState::concurrent_marking_flag_.Enter();
  }
  static void ExitIncrementalOrConcurrentMarking() {
    ProcessHeapState::concurrent_marking_flag_.Exit();
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_PROCESS_HEAP_STATE_H_
