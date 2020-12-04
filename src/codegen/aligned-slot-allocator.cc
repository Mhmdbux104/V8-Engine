// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/aligned-slot-allocator.h"

#include "src/base/bits.h"
#include "src/base/logging.h"

namespace v8 {
namespace internal {

int AlignedSlotAllocator::NextSlot(int slots) const {
  DCHECK_GT(slots, 0);
  if (slots <= 1 && IsValid(next1_)) return next1_;
  if (slots <= 2 && IsValid(next2_)) return next2_;
  DCHECK(IsValid(next4_));
  if (slots <= 4) return next4_;
  UNREACHABLE();
}

int AlignedSlotAllocator::Allocate(int slots) {
  // |next4_| is 4-aligned, |next2_| is 2-aligned.
  DCHECK_EQ(0, next4_ & 3);
  DCHECK_IMPLIES(IsValid(next2_), (next2_ & 1) == 0);
  int result = kInvalidSlot;
  switch (slots) {
    case 1: {
      if (IsValid(next1_)) {
        result = next1_;
        next1_ = kInvalidSlot;
      } else if (IsValid(next2_)) {
        result = next2_;
        next1_ = result + 1;
        next2_ = kInvalidSlot;
      } else {
        result = next4_;
        next1_ = result + 1;
        next2_ = result + 2;
        next4_ += 4;
      }
      break;
    }
    case 2: {
      if (IsValid(next2_)) {
        result = next2_;
        next2_ = kInvalidSlot;
      } else {
        result = next4_;
        next2_ = result + 2;
        next4_ += 4;
      }
      break;
    }
    case 4: {
      result = next4_;
      next4_ += 4;
      break;
    }
    default:
      UNREACHABLE();
      break;
  }
  DCHECK(IsValid(result));
  end_ = std::max(end_, result + slots);
  return result;
}

int AlignedSlotAllocator::Reserve(int slots) {
  DCHECK_GE(slots, 0);
  // Reserve slots at |end_|, invalidate fragments below the new |end_|, and
  // add any new fragments beyond the new |end_|.
  int result = end_;
  end_ += slots;
  switch (end_ & 3) {
    case 0: {
      next1_ = next2_ = kInvalidSlot;
      next4_ = end_;
      break;
    }
    case 1: {
      next1_ = end_;
      next2_ = end_ + 1;
      next4_ = end_ + 3;
      break;
    }
    case 2: {
      next1_ = kInvalidSlot;
      next2_ = end_;
      next4_ = end_ + 2;
      break;
    }
    case 3: {
      next1_ = end_;
      next2_ = kInvalidSlot;
      next4_ = end_ + 1;
      break;
    }
  }
  return result;
}

int AlignedSlotAllocator::Align(int slots) {
  DCHECK(base::bits::IsPowerOfTwo(slots));
  DCHECK_LE(slots, 4);
  int mask = slots - 1;
  int misalignment = end_ & mask;
  int padding = (slots - misalignment) & mask;
  return Reserve(padding);
}

}  // namespace internal
}  // namespace v8
