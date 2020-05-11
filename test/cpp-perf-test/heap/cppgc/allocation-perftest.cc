// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>
#include <string>

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/heap.h"
#include "src/base/platform/time.h"
#include "src/heap/cppgc/heap.h"
#include "test/cpp-perf-test/heap/cppgc/utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class AllocationPerfTest : public ::testing::Test {
 protected:
  static void SetUpTestSuite() {
    page_allocator_ = std::make_unique<v8::base::PageAllocator>();
    cppgc::InitializePlatform(page_allocator_.get());
  }
  static void TearDownTestSuite() {
    cppgc::ShutdownPlatform();
    page_allocator_.reset();
  }

  AllocationPerfTest() : heap_(Heap::Create()) {}

  cppgc::Heap* GetHeap() const { return heap_.get(); }

 private:
  static std::unique_ptr<cppgc::PageAllocator> page_allocator_;
  std::unique_ptr<cppgc::Heap> heap_;
};

std::unique_ptr<cppgc::PageAllocator> AllocationPerfTest::page_allocator_;

class TinyObject final : public GarbageCollected<TinyObject> {};
class LargeObject final : public GarbageCollected<LargeObject> {
 public:
  char padding[kLargeObjectSizeThreshold + 1];
};

}  // namespace

TEST_F(AllocationPerfTest, Allocate10MTiny) {
  constexpr size_t kTargetMemoryBytes = 10 * MB;
  constexpr size_t kObjectBytes = sizeof(TinyObject);
  constexpr size_t kNumObjects = kTargetMemoryBytes / kObjectBytes;

  auto* heap = GetHeap();
  Heap::NoGCScope no_gc_scope_(Heap::From(heap));
  auto delta = TimedRun([heap]() {
    for (size_t i = 0; i < kNumObjects; ++i) {
      MakeGarbageCollected<TinyObject>(heap);
    }
  });
  ResultsReporter reporter("Allocation", "Allocate10MTiny");
  Metric throughput("throughput", "Mbytes/s");
  reporter.Report(throughput, static_cast<double>(kNumObjects * kObjectBytes) /
                                  MB / delta.InSecondsF());
}

TEST_F(AllocationPerfTest, Allocate10MLarge) {
  constexpr size_t kTargetMemoryBytes = 10 * MB;
  constexpr size_t kObjectBytes = sizeof(LargeObject);
  constexpr size_t kNumObjects = kTargetMemoryBytes / kObjectBytes + 1;

  auto* heap = GetHeap();
  Heap::NoGCScope no_gc_scope_(Heap::From(heap));
  auto delta = TimedRun([heap]() {
    for (size_t i = 0; i < kNumObjects; ++i) {
      MakeGarbageCollected<LargeObject>(heap);
    }
  });
  ResultsReporter reporter("Allocation", "Allocate10MLarge");
  Metric throughput("throughput", "Mbytes/s");
  reporter.Report(throughput, static_cast<double>(kNumObjects * kObjectBytes) /
                                  MB / delta.InSecondsF());
}

}  // namespace internal
}  // namespace cppgc
