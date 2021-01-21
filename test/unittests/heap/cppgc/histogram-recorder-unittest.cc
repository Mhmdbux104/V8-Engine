// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/histogram-recorder.h"

#include "src/heap/cppgc/stats-collector.h"
#include "test/unittests/heap/cppgc/tests.h"

namespace cppgc {
namespace internal {

namespace {
class HistogramRecorderImpl final : public HistogramRecorder {
 public:
  void AddMainThreadEvent(const HistogramCycleEndSamples& event,
                          ContextId context_id) final {
    HistogramCycleEndSamples_event = event;
    HistogramCycleEndSamples_callcount++;
  }
  void AddMainThreadEvent(const HistogramIncrementalMarkSample& event,
                          ContextId context_id) final {
    HistogramIncrementalMarkSample_event = event;
    HistogramIncrementalMarkSample_callcount++;
  }
  void AddMainThreadEvent(const HistogramIncrementalSweepSample& event,
                          ContextId context_id) final {
    HistogramIncrementalSweepSample_event = event;
    HistogramIncrementalSweepSample_callcount++;
  }

  static size_t HistogramCycleEndSamples_callcount;
  static HistogramCycleEndSamples HistogramCycleEndSamples_event;
  static size_t HistogramIncrementalMarkSample_callcount;
  static HistogramIncrementalMarkSample HistogramIncrementalMarkSample_event;
  static size_t HistogramIncrementalSweepSample_callcount;
  static HistogramIncrementalSweepSample HistogramIncrementalSweepSample_event;
};

// static
size_t HistogramRecorderImpl::HistogramCycleEndSamples_callcount = 0u;
HistogramRecorderImpl::HistogramCycleEndSamples
    HistogramRecorderImpl::HistogramCycleEndSamples_event;
size_t HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount = 0u;
HistogramRecorderImpl::HistogramIncrementalMarkSample
    HistogramRecorderImpl::HistogramIncrementalMarkSample_event;
size_t HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount = 0u;
HistogramRecorderImpl::HistogramIncrementalSweepSample
    HistogramRecorderImpl::HistogramIncrementalSweepSample_event;

class HistogramRecorderTest : public testing::TestWithHeap {
 public:
  HistogramRecorderTest() : stats(Heap::From(GetHeap())->stats_collector()) {
    stats->SetHistogramRecorderForTesting(
        std::make_unique<HistogramRecorderImpl>());
  }

  void StartGC() {
    stats->NotifyMarkingStarted(
        GarbageCollector::Config::CollectionType::kMajor,
        GarbageCollector::Config::IsForcedGC::kNotForced);
  }
  void EndGC(size_t marked_bytes) {
    stats->NotifyMarkingCompleted(marked_bytes);
    stats->NotifySweepingCompleted();
  }

  StatsCollector* stats;
};

void Wait1ms() {
  v8::base::TimeTicks ms_deadline =
      v8::base::TimeTicks::Now() + v8::base::TimeDelta::FromMilliseconds(1);
  while (v8::base::TimeTicks::Now() < ms_deadline) {
    // Force time to progress before destroying scope.
  }
}
}  // namespace

TEST_F(HistogramRecorderTest, IncrementalScopesReportedImmediately) {
  HistogramRecorderImpl::HistogramCycleEndSamples_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount = 0u;
  StartGC();
  {
    EXPECT_EQ(0u,
              HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount);
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kIncrementalMark);
      Wait1ms();
    }
    EXPECT_EQ(1u,
              HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramIncrementalMarkSample_event
                      .duration_ms);
  }
  {
    EXPECT_EQ(0u,
              HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount);
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kIncrementalSweep);
      Wait1ms();
    }
    EXPECT_EQ(1u,
              HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramIncrementalSweepSample_event
                      .duration_ms);
  }
  EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_callcount);
  EndGC(0);
}

TEST_F(HistogramRecorderTest, AtomicScopesNotReportedImmediately) {
  HistogramRecorderImpl::HistogramCycleEndSamples_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount = 0u;
  StartGC();
  {
    StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                       StatsCollector::kAtomicMark);
  }
  {
    StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                       StatsCollector::kAtomicWeak);
  }
  {
    StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                       StatsCollector::kAtomicCompact);
  }
  {
    StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                       StatsCollector::kAtomicSweep);
  }
  EXPECT_EQ(0u,
            HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount);
  EXPECT_EQ(0u,
            HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount);
  EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_callcount);
  EndGC(0);
}

TEST_F(HistogramRecorderTest, CycleEndHistogramReportedOnGcEnd) {
  HistogramRecorderImpl::HistogramCycleEndSamples_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount = 0u;
  HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount = 0u;
  StartGC();
  EndGC(0);
  EXPECT_EQ(0u,
            HistogramRecorderImpl::HistogramIncrementalMarkSample_callcount);
  EXPECT_EQ(0u,
            HistogramRecorderImpl::HistogramIncrementalSweepSample_callcount);
  EXPECT_EQ(1u, HistogramRecorderImpl::HistogramCycleEndSamples_callcount);
}

TEST_F(HistogramRecorderTest, CycleEndHistogramReportsValuesForAtomicScopes) {
  {
    StartGC();
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kAtomicMark);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_LT(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kAtomicWeak);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_LT(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kAtomicCompact);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kAtomicSweep);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_LT(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kIncrementalMark);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledScope scope(*Heap::From(GetHeap()),
                                         StatsCollector::kIncrementalSweep);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_mark_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_weak_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .atomic_compact_ms);
    EXPECT_EQ(
        0u,
        HistogramRecorderImpl::HistogramCycleEndSamples_event.atomic_sweep_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_mark_ms);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .incremental_sweep_ms);
  }
}

TEST_F(HistogramRecorderTest, ConcurrentSamplesAreReported) {
  {
    StartGC();
    EndGC(0);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledConcurrentScope scope(
          *Heap::From(GetHeap()), StatsCollector::kConcurrentMark);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_mark_ms);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_sweep_ms);
  }
  {
    StartGC();
    {
      StatsCollector::EnabledConcurrentScope scope(
          *Heap::From(GetHeap()), StatsCollector::kConcurrentSweep);
      Wait1ms();
    }
    EndGC(0);
    EXPECT_EQ(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_mark_ms);
    EXPECT_LT(0u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .concurrent_sweep_ms);
  }
}

TEST_F(HistogramRecorderTest, ObjectSizeHistogramSamplesNoAllocations) {
  // Populate previous event.
  StartGC();
  EndGC(1000);
  // Populate current event.
  StartGC();
  EndGC(800);
  EXPECT_EQ(1000u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                       .objects_before_bytes);
  EXPECT_EQ(800u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .objects_after_bytes);
  EXPECT_EQ(200u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .objects_freed_bytes);
  EXPECT_EQ(
      0u,
      HistogramRecorderImpl::HistogramCycleEndSamples_event.memory_freed_bytes);
}

TEST_F(HistogramRecorderTest, ObjectSizeHistogramSamplesWithAllocations) {
  // Populate previous event.
  StartGC();
  EndGC(1000);
  // Populate current event.
  StartGC();
  stats->NotifyAllocation(300);
  stats->NotifyFreedMemory(700);
  stats->NotifyMarkingCompleted(800);
  stats->NotifyAllocation(150);
  stats->NotifyFreedMemory(400);
  stats->NotifySweepingCompleted();
  EXPECT_EQ(1300u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                       .objects_before_bytes);
  EXPECT_EQ(950u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .objects_after_bytes);
  EXPECT_EQ(500u, HistogramRecorderImpl::HistogramCycleEndSamples_event
                      .objects_freed_bytes);
  EXPECT_EQ(
      400u,
      HistogramRecorderImpl::HistogramCycleEndSamples_event.memory_freed_bytes);
}

}  // namespace internal
}  // namespace cppgc
