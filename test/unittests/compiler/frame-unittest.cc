// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/frame.h"

#include "testing/gtest-support.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {
constexpr int kFrameFixedSize = 3;
}  // namespace

class FrameTest : public ::testing::Test {
 public:
  FrameTest() = default;
  ~FrameTest() override = default;
};

TEST_F(FrameTest, Constructor) {
  Frame frame(kFrameFixedSize);
  EXPECT_EQ(kFrameFixedSize, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, ReserveSpillSlots) {
  Frame frame(kFrameFixedSize);
  constexpr int kReservedSlots = 3;

  frame.ReserveSpillSlots(kReservedSlots);
  EXPECT_EQ(kFrameFixedSize + kReservedSlots, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(kReservedSlots, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, EnsureReturnSlots) {
  Frame frame(kFrameFixedSize);
  constexpr int kFirstReturns = 3;
  constexpr int kSecondReturns = 5;
  constexpr int kThirdReturns = 2;

  frame.EnsureReturnSlots(kFirstReturns);
  EXPECT_EQ(kFrameFixedSize + kFirstReturns, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(kFirstReturns, frame.GetReturnSlotCount());

  // Returns should grow by 2 slots.
  frame.EnsureReturnSlots(kSecondReturns);
  EXPECT_EQ(kFrameFixedSize + kSecondReturns, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(kSecondReturns, frame.GetReturnSlotCount());

  // Returns shouldn't grow.
  frame.EnsureReturnSlots(kThirdReturns);
  EXPECT_EQ(kFrameFixedSize + kSecondReturns, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(kSecondReturns, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, AllocateSavedCalleeRegisterSlots) {
  Frame frame(kFrameFixedSize);
  constexpr int kFirstSlots = 3;
  constexpr int kSecondSlots = 1;

  frame.AllocateSavedCalleeRegisterSlots(kFirstSlots);
  EXPECT_EQ(kFrameFixedSize + kFirstSlots, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());

  frame.AllocateSavedCalleeRegisterSlots(kSecondSlots);
  EXPECT_EQ(kFrameFixedSize + kFirstSlots + kSecondSlots,
            frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(0, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, AlignSavedCalleeRegisterSlots) {
  Frame frame(kFrameFixedSize);
  constexpr int kSlots = 2;  // An even number leaves the slots misaligned.

  frame.AllocateSavedCalleeRegisterSlots(kSlots);

  // Align, which should add 1 padding slot.
  frame.AlignSavedCalleeRegisterSlots(2 * kSystemPointerSize);
  EXPECT_EQ(kFrameFixedSize + kSlots + 1, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(1, frame.GetSpillSlotCount());  // padding
  EXPECT_EQ(0, frame.GetReturnSlotCount());

  // Align again, which should not add a padding slot.
  frame.AlignSavedCalleeRegisterSlots(2 * kSystemPointerSize);
  EXPECT_EQ(kFrameFixedSize + kSlots + 1, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(1, frame.GetSpillSlotCount());  // padding
  EXPECT_EQ(0, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, AllocateSpillSlot) {
  Frame frame(kFrameFixedSize);
  constexpr int kOneSlot = kSystemPointerSize;
  constexpr int kTwoSlots = 2 * kSystemPointerSize;

  // Alllocate a double slot, which must add 1 padding slot. Frame returns the
  // last index of the 2 slot allocation.
  EXPECT_EQ(kFrameFixedSize + 2, frame.AllocateSpillSlot(kTwoSlots, kTwoSlots));
  EXPECT_EQ(kFrameFixedSize + 3, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(3, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());

  // Allocate a single slot, which should take the padding slot.
  EXPECT_EQ(kFrameFixedSize, frame.AllocateSpillSlot(kOneSlot, kOneSlot));
  EXPECT_EQ(kFrameFixedSize + 3, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(3, frame.GetSpillSlotCount());
  EXPECT_EQ(0, frame.GetReturnSlotCount());
}

TEST_F(FrameTest, AllocateSpillSlotWithReturns) {
  Frame frame(kFrameFixedSize);
  constexpr int kReturns = 2;
  constexpr int kOneSlot = kSystemPointerSize;
  constexpr int kTwoSlots = 2 * kSystemPointerSize;

  frame.EnsureReturnSlots(kReturns);

  // Alllocate a double slot, which must add 1 padding slot. Frame returns the
  // last index of the 2 slot allocation.
  EXPECT_EQ(kFrameFixedSize + 2, frame.AllocateSpillSlot(kTwoSlots, kTwoSlots));
  EXPECT_EQ(kFrameFixedSize + kReturns + 3, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(3, frame.GetSpillSlotCount());
  EXPECT_EQ(kReturns, frame.GetReturnSlotCount());

  // Allocate a single slot, which should take the padding slot.
  EXPECT_EQ(kFrameFixedSize, frame.AllocateSpillSlot(kOneSlot, kOneSlot));
  EXPECT_EQ(kFrameFixedSize + kReturns + 3, frame.GetTotalFrameSlotCount());
  EXPECT_EQ(kFrameFixedSize, frame.GetFixedSlotCount());
  EXPECT_EQ(3, frame.GetSpillSlotCount());
  EXPECT_EQ(kReturns, frame.GetReturnSlotCount());
}

// int AllocateSpillSlot(int width, int alignment = 0) {
//   DCHECK_EQ(GetTotalFrameSlotCount(),
//             fixed_slot_count_ + spill_slot_count_ + return_slot_count_);
//   int actual_width = std::max({width, AlignedSlotAllocator::kSlotSize});
//   int actual_alignment =
//       std::max({alignment, AlignedSlotAllocator::kSlotSize});
//   int slots = AlignedSlotAllocator::NumSlotsForWidth(actual_width);
//   int old_end = slot_allocator_.Size();
//   int slot;
//   if (actual_width == actual_alignment) {
//     // Simple allocation, alignment equal to width.
//     slot = slot_allocator_.Allocate(slots);
//   } else {
//     // Complex allocation, alignment different from width.
//     if (actual_alignment > AlignedSlotAllocator::kSlotSize) {
//       // Alignment required.
//       int alignment_in_slots =
//           AlignedSlotAllocator::NumSlotsForWidth(actual_alignment);
//       slot_allocator_.Align(alignment_in_slots);
//     }
//     slot = slot_allocator_.AllocateUnaligned(slots);
//   }
//   int end = slot_allocator_.Size();

//   spill_slot_count_ += end - old_end;
//   return slot + slots - return_slot_count_ - 1;
// }

}  // namespace compiler
}  // namespace internal
}  // namespace v8
