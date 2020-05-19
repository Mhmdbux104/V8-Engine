// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <algorithm>
#include <set>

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

size_t g_destructor_callcount;

template <size_t Size>
class Finalizable : public GarbageCollected<Finalizable<Size>> {
 public:
  virtual ~Finalizable() { ++g_destructor_callcount; }

  virtual void Trace(cppgc::Visitor*) const {}

 private:
  char array[Size];
};

using RegularFinalizable = Finalizable<32>;
using LargeFinalizable = Finalizable<kLargeObjectSizeThreshold * 2>;

template <size_t Size>
class NonFinalizable : public GarbageCollected<NonFinalizable<Size>> {
 public:
  virtual void Trace(cppgc::Visitor*) const {}

 private:
  char array[Size];
};

using RegularNonFinalizable = NonFinalizable<32>;
using LargeNonFinalizable = NonFinalizable<kLargeObjectSizeThreshold * 2>;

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

TEST_F(ConcurrentSweeperTest, DeferredFinalization) {
  static constexpr size_t kNumberOfObjects = 10;
  std::set<BasePage*> pages;

  BaseSpace* space = nullptr;
  for (size_t i = 0; i < kNumberOfObjects; ++i) {
    auto* object = MakeGarbageCollected<RegularFinalizable>(GetHeap());
    auto* page = BasePage::FromPayload(object);
    pages.insert(page);
    if (!space) space = page->space();
  }

  StartSweeping();

  GetPlatform().WaitAllBackgroundTasks();

  EXPECT_EQ(0u, g_destructor_callcount);
  // Check that pages are not returned.
  for (auto* page : pages) {
    EXPECT_EQ(space->end(), std::find(space->begin(), space->end(), page));
  }

  FinishSweeping();

  EXPECT_EQ(kNumberOfObjects, g_destructor_callcount);
}

// TODO(chromium:1056170): Add more tests.

}  // namespace internal
}  // namespace cppgc
