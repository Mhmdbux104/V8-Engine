// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HISTOGRAM_RECORDER_H_
#define INCLUDE_CPPGC_HISTOGRAM_RECORDER_H_

#include <atomic>
#include <map>
#include <string>

#include "cppgc/internal/logging.h"

namespace cppgc {

namespace internal {
class StatsCollector;
}  // namespace internal

/**
 * Base class used for reporting GC statistics histograms. Embedders interested
 * in collecting histgorams should implement the virtual AddMainThreadEvent
 * methods below and pass an instance of the implementation during Heap
 * creation.
 */
class HistogramRecorder {
 public:
  struct HistogramCycleEndSamples {
    int64_t atomic_mark_ms;
    int64_t atomic_weak_ms;
    int64_t atomic_compact_ms;
    int64_t atomic_sweep_ms;
    int64_t incremental_mark_ms;
    int64_t incremental_sweep_ms;
    int64_t concurrent_mark_ms;
    int64_t concurrent_sweep_ms;

    int64_t objects_before_bytes;
    int64_t objects_after_bytes;
    int64_t objects_freed_bytes;
    int64_t memory_freed_bytes;
  };

  struct HistogramIncrementalMarkSample {
    int64_t duration_ms;
  };

  struct HistogramIncrementalSweepSample {
    int64_t duration_ms;
  };

  /*
   * Used to identify the Heap reporting the histograms in case the same
   *  HistogramRecorder is used for several Heaps.
   */
  class ContextId {
   public:
    ContextId() : id_(kEmptyId) {}

    bool IsEmpty() const { return id_ == kEmptyId; }
    static const ContextId Empty() { return ContextId{kEmptyId}; }

    bool operator==(const ContextId& other) const { return id_ == other.id_; }
    bool operator!=(const ContextId& other) const { return id_ != other.id_; }

   private:
    friend class internal::StatsCollector;

    explicit ContextId(uintptr_t id) : id_(id) {}

    static ContextId GetNewContextId() {
      static std::atomic<uintptr_t> next_context_id{kEmptyId + 1};
      return ContextId(next_context_id.fetch_add(1));
    }

    static constexpr uintptr_t kEmptyId = 0;
    static uintptr_t last_used_context_id_;
    uintptr_t id_;
  };

  virtual ~HistogramRecorder() = default;

  virtual void AddMainThreadEvent(const HistogramCycleEndSamples& event,
                                  ContextId context_id) {}
  virtual void AddMainThreadEvent(const HistogramIncrementalMarkSample& event,
                                  ContextId context_id) {}
  virtual void AddMainThreadEvent(const HistogramIncrementalSweepSample& event,
                                  ContextId context_id) {}
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_HISTOGRAM_RECORDER_H_
