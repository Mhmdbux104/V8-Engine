// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/aligned-slot-allocator.h"

#include "testing/gtest-support.h"

namespace v8 {
namespace internal {

class AlignedSlotAllocatorUnitTest : public ::testing::Test {
 public:
  AlignedSlotAllocatorUnitTest() = default;
  ~AlignedSlotAllocatorUnitTest() override = default;

  void Allocate(int size, int expected) {
    int next = allocator_.NextSlot(size);
    int result = allocator_.Allocate(size);
    EXPECT_EQ(next, result);                // NextSlot/Allocate are consistent.
    EXPECT_EQ(expected, result);            // result is expected
    EXPECT_EQ(0, result * 4 & (size - 1));  // result is aligned to size
  }

  AlignedSlotAllocator allocator_;
};

TEST_F(AlignedSlotAllocatorUnitTest, Allocate4) {
  Allocate(4, 0);
  EXPECT_EQ(2, allocator_.NextSlot(8));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  Allocate(4, 1);
  EXPECT_EQ(2, allocator_.NextSlot(8));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  Allocate(4, 2);
  EXPECT_EQ(4, allocator_.NextSlot(8));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  Allocate(4, 3);
  EXPECT_EQ(4, allocator_.NextSlot(8));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  // Make sure we use 4-fragments.
  Allocate(4, 4);
  Allocate(8, 6);
  Allocate(4, 5);

  // Make sure we use 8-fragments.
  Allocate(8, 8);
  Allocate(4, 10);
  Allocate(4, 11);
}

TEST_F(AlignedSlotAllocatorUnitTest, Allocate8) {
  Allocate(8, 0);
  EXPECT_EQ(2, allocator_.NextSlot(4));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  Allocate(8, 2);
  EXPECT_EQ(4, allocator_.NextSlot(4));
  EXPECT_EQ(4, allocator_.NextSlot(16));

  // Make sure we use 8-fragments.
  Allocate(4, 4);
  Allocate(8, 6);
  Allocate(8, 8);
}

TEST_F(AlignedSlotAllocatorUnitTest, Allocate16) {
  Allocate(16, 0);
  EXPECT_EQ(4, allocator_.NextSlot(4));
  EXPECT_EQ(4, allocator_.NextSlot(8));

  Allocate(4, 4);
  Allocate(16, 8);

  Allocate(8, 6);
  Allocate(16, 12);
}

}  // namespace internal
}  // namespace v8
