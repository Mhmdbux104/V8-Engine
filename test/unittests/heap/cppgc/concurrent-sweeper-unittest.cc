// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/allocation.h"
#include "include/cppgc/platform.h"
#include "include/v8-platform.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-visitor.h"
#include "src/heap/cppgc/raw-heap.h"
#include "src/heap/cppgc/sweeper.h"
#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class ResetLocalAllocationBufferVisitor final
    : public HeapVisitor<ResetLocalAllocationBufferVisitor> {
 public:
  bool VisitLargePageSpace(LargePageSpace*) { return true; }
  bool VisitNormalPageSpace(NormalPageSpace* space) {
    space->ResetLinearAllocationBuffer();
    return true;
  }
};

void ResetLocalAllocationBuffers(Heap* heap) {
  ResetLocalAllocationBufferVisitor visitor;
  visitor.Traverse(&heap->raw_heap());
}

template <size_t Size>
class NonFinalized : public GarbageCollected<NonFinalized<Size>> {
 public:
  virtual void Trace(cppgc::Visitor*) const {}

 private:
  char array[Size];
};

using NonFinalizedRegular = NonFinalized<32>;
using NonFinalizedLarge = NonFinalized<kLargeObjectSizeThreshold * 2>;

size_t g_destructor_callcount;

template <size_t Size>
class Finalized : public GarbageCollected<Finalized<Size>> {
 public:
  virtual ~Finalized() { ++g_destructor_callcount; }

  virtual void Trace(cppgc::Visitor*) const {}

 private:
  char array[Size];
};

using FinalizedRegular = Finalized<32>;
using FinalizedLarge = Finalized<kLargeObjectSizeThreshold * 2>;

class ConcurrentSweeperTest : public testing::TestWithHeap {
 public:
  ConcurrentSweeperTest() { g_destructor_callcount = 0; }

  void StartSweeping() {
    Heap* heap = Heap::From(GetHeap());
    ResetLocalAllocationBuffers(heap);
    Sweeper& sweeper = heap->sweeper();
    sweeper.Start(Sweeper::Config::kIncrementalAndConcurrent);
  }

  void FinishSweeping() {
    Heap* heap = Heap::From(GetHeap());
    Sweeper& sweeper = heap->sweeper();
    sweeper.Finish();
  }

  const RawHeap& GetRawHeap() const {
    const Heap* heap = Heap::From(GetHeap());
    return heap->raw_heap();
  }
};

}  // namespace

TEST_F(ConcurrentSweeperTest, Start) {
  static constexpr size_t kNumberOfObjects = 10;
  for (size_t i = 0; i < kNumberOfObjects; ++i) {
    MakeGarbageCollected<Finalized<32>>(GetHeap());
  }

  StartSweeping();
  GetPlatform().WaitAllBackgroundTasks();

  EXPECT_EQ(4u, g_destructor_callcount);
  FinishSweeping();
  EXPECT_EQ(kNumberOfObjects, g_destructor_callcount);
}

}  // namespace internal
}  // namespace cppgc
