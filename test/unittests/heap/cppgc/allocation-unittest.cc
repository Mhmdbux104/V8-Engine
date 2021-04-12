// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/allocation.h"

#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class AllocationTest : public testing::TestWithHeap {
 public:
  void ClearOutAllGarbage() {
    PreciseGC();
    auto* heap = internal::Heap::From(GetHeap());
    size_t old_used = heap->CollectStatistics(cppgc::HeapStatistics::kDetailed)
                          .used_size_bytes;
    while (true) {
      PreciseGC();
      size_t used = heap->CollectStatistics(cppgc::HeapStatistics::kDetailed)
                        .used_size_bytes;
      if (used >= old_used) break;
      old_used = used;
    }
  }
};

struct GCed : GarbageCollected<GCed> {
  void Trace(cppgc::Visitor*) const {}
};

class HeapAllocatedArray : public GarbageCollected<HeapAllocatedArray> {
 public:
  HeapAllocatedArray() {
    for (int i = 0; i < kArraySize; ++i) {
      array_[i] = i % 128;
    }
  }

  int8_t at(size_t i) { return array_[i]; }
  void Trace(Visitor* visitor) const {}

 private:
  static const int kArraySize = 1000;
  int8_t array_[kArraySize];
};

}  // namespace

TEST_F(AllocationTest, SimpleAllocation) {
  Heap* heap = internal::Heap::From(GetHeap());
  ClearOutAllGarbage();
  EXPECT_EQ(0u, testing::ObjectSizeCounter().GetSize(&heap->raw_heap()));

  // Allocate an object in the heap.
  HeapAllocatedArray* array =
      MakeGarbageCollected<HeapAllocatedArray>(GetAllocationHandle());
  EXPECT_TRUE(testing::ObjectSizeCounter().GetSize(&heap->raw_heap()) >=
              sizeof(HeapAllocatedArray));

  // Sanity check of the contents in the heap.
  EXPECT_EQ(0, array->at(0));
  EXPECT_EQ(42, array->at(42));
  EXPECT_EQ(0, array->at(128));
  EXPECT_EQ(999 % 128, array->at(999));
}

TEST_F(AllocationTest, FreelistReuse) {
  ClearOutAllGarbage();

  for (int i = 0; i < 100; i++)
    MakeGarbageCollected<GCed>(GetAllocationHandle());
  GCed* p1 = MakeGarbageCollected<GCed>(GetAllocationHandle());
  PreciseGC();
  // In non-production builds, we delay reusing freed memory for at least
  // one GC cycle.
  for (int i = 0; i < 100; i++) {
    GCed* p2 = MakeGarbageCollected<GCed>(GetAllocationHandle());
    EXPECT_NE(p1, p2);
  }

  PreciseGC();
  PreciseGC();
  // Now the freed memory in the first GC should be reused.
  bool reused_memory_found = false;
  for (int i = 0; i < 10000; i++) {
    GCed* p2 = MakeGarbageCollected<GCed>(GetAllocationHandle());
    if (p1 == p2) {
      reused_memory_found = true;
      break;
    }
  }
  EXPECT_TRUE(reused_memory_found);
}

}  // namespace internal
}  // namespace cppgc
