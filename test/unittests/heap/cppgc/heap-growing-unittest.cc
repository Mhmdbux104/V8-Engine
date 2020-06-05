// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-growing.h"

#include "include/cppgc/platform.h"
#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/stats-collector.h"
#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class FakeGarbageCollector : public GarbageCollector {
 public:
  explicit FakeGarbageCollector(StatsCollector* stats_collector)
      : stats_collector_(stats_collector) {}

  void SetLiveBytes(size_t live_bytes) { live_bytes_ = live_bytes; }

  void CollectGarbage(GarbageCollector::Config config) override {
    stats_collector_->NotifyMarkingStarted();
    stats_collector_->NotifyMarkingCompleted(live_bytes_);
    stats_collector_->NotifySweepingCompleted();
    callcount_++;
  }

  size_t epoch() const override { return callcount_; }

 private:
  StatsCollector* stats_collector_;
  size_t live_bytes_ = 0;
  size_t callcount_ = 0;
};

class MockGarbageCollector : public GarbageCollector {
 public:
  MOCK_METHOD1(CollectGarbage, void(GarbageCollector::Config));
  MOCK_CONST_METHOD0(epoch, size_t());
};

void FakeAllocate(StatsCollector* stats_collector, size_t bytes) {
  stats_collector->NotifyAllocation(bytes);
  stats_collector->NotifySafePointForConservativeCollection();
}

constexpr size_t kMinimumHeapLimit = kPageSize;
static_assert(kMinimumHeapLimit > StatsCollector::kAllocationThresholdBytes,
              "Test below work with kMinimumHeapLimit only and rely on the "
              "fact that it also triggers AllocationObserver updates.");

constexpr size_t kObjectSizeTriggeringGC = kMinimumHeapLimit + 1;

}  // namespace

TEST(HeapGrowingTest, ConservativeGCInvoked) {
  StatsCollector stats_collector;
  MockGarbageCollector gc;
  cppgc::Heap::ResourceConstraints constraints;
  // Force GC at the first update.
  constraints.initial_heap_size = kMinimumHeapLimit;
  HeapGrowing growing(&gc, &stats_collector, constraints);
  EXPECT_CALL(gc, CollectGarbage(::testing::_));
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC);
}

TEST(HeapGrowingTest, InitialHeapSize) {
  StatsCollector stats_collector;
  MockGarbageCollector gc;
  cppgc::Heap::ResourceConstraints constraints;
  // Force GC at the first update.
  constraints.initial_heap_size = kMinimumHeapLimit;
  HeapGrowing growing(&gc, &stats_collector, constraints);
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC - 1);
  EXPECT_CALL(gc, CollectGarbage(::testing::_));
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC - 1);
}

TEST(HeapGrowingTest, FixedGrowingFactor) {
  StatsCollector stats_collector;
  FakeGarbageCollector gc(&stats_collector);
  cppgc::Heap::ResourceConstraints constraints;
  // Force GC at the first update.
  constraints.initial_heap_size = kMinimumHeapLimit;
  constraints.fixed_growing_factor = 2;
  HeapGrowing growing(&gc, &stats_collector, constraints);
  EXPECT_EQ(0u, gc.epoch());
  gc.SetLiveBytes(kObjectSizeTriggeringGC);
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC);
  EXPECT_EQ(1u, gc.epoch());
  EXPECT_EQ(2 * kObjectSizeTriggeringGC, growing.limit());
  // Exactly matching limit.
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC);
  EXPECT_EQ(1u, gc.epoch());
  gc.SetLiveBytes(3 * kObjectSizeTriggeringGC);
  FakeAllocate(&stats_collector, kObjectSizeTriggeringGC);
  EXPECT_EQ(2u, gc.epoch());
  EXPECT_EQ(6 * kObjectSizeTriggeringGC, growing.limit());
}

}  // namespace internal
}  // namespace cppgc
