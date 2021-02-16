// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_PROCESS_HEAP_STATISTICS_H_
#define INCLUDE_CPPGC_INTERNAL_PROCESS_HEAP_STATISTICS_H_

#include "cppgc/internal/atomic-entry-flag.h"
#include "v8config.h"  // NOLINT(build/include_directory)

namespace cppgc {
namespace internal {

class ProcessHeapStatisticsUpdater;

class V8_EXPORT ProcessHeapStatistics final {
 public:
  static bool IsAnyIncrementalOrConcurrentMarking() {
    return concurrent_marking_flag_.MightBeEntered();
  }

 private:
  static AtomicEntryFlag concurrent_marking_flag_;

  friend class ProcessHeapStatisticsUpdater;
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_PROCESS_HEAP_STATISTICS_H_
