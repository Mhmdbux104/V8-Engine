// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/workstealing-marking-deque.h"

#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

class HeapObject {};

TEST(StackSegment, Push) {
  StackSegment s;
  for (size_t i = 0; i < StackSegment::kNumEntries; i++) {
    EXPECT_TRUE(s.Push(nullptr));
  }
}

TEST(StackSegment, PushPop) {
  StackSegment s;
  for (size_t i = 0; i < StackSegment::kNumEntries; i++) {
    EXPECT_TRUE(s.Push(reinterpret_cast<HeapObject*>(i)));
  }
  HeapObject* result = nullptr;
  for (size_t i = StackSegment::kNumEntries; i > 0; i--) {
    EXPECT_TRUE(s.Pop(&result));
    EXPECT_EQ(i - 1, reinterpret_cast<size_t>(result));
  }
}

TEST(StackSegment, IsEmpty) {
  StackSegment s;
  EXPECT_TRUE(s.IsEmpty());
}

TEST(StackSegment, IsFull) {
  StackSegment s;
  for (size_t i = 0; i < StackSegment::kNumEntries; i++) {
    EXPECT_TRUE(s.Push(nullptr));
  }
  EXPECT_TRUE(s.IsFull());
}

TEST(StackSegment, PushFailFull) {
  StackSegment s;
  for (size_t i = 0; i < StackSegment::kNumEntries; i++) {
    EXPECT_TRUE(s.Push(nullptr));
  }
  EXPECT_FALSE(s.Push(nullptr));
}

TEST(StackSegment, PopFailEmpty) {
  StackSegment s;
  HeapObject* object = nullptr;
  EXPECT_FALSE(s.Pop(&object));
}

TEST(StackSegment, Clear) {
  StackSegment s;
  for (size_t i = 0; i < StackSegment::kNumEntries; i++) {
    EXPECT_TRUE(s.Push(nullptr));
  }
  s.Clear();
  EXPECT_TRUE(s.IsEmpty());
}

TEST(WorkStealingMarkingDeque, LocalEmpty) {
  WorkStealingMarkingDeque marking_deque;
  LocalWorkStealingMarkingDeque local_marking_deque(&marking_deque, 0);
  EXPECT_TRUE(local_marking_deque.IsEmpty());
}

TEST(WorkStealingMarkingDeque, LocalPushPop) {
  WorkStealingMarkingDeque marking_deque;
  LocalWorkStealingMarkingDeque local_marking_deque(&marking_deque, 0);
  HeapObject* object1 = new HeapObject();
  HeapObject* object2 = nullptr;
  EXPECT_TRUE(local_marking_deque.Push(object1));
  EXPECT_FALSE(local_marking_deque.IsEmpty());
  EXPECT_TRUE(local_marking_deque.Pop(&object2));
  EXPECT_EQ(object1, object2);
  delete object1;
}

}  // namespace internal
}  // namespace v8
