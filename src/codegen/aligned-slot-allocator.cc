// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/aligned-slot-allocator.h"

#include "src/base/logging.h"

namespace v8 {
namespace internal {

namespace {}  // namespace

int AlignedSlotAllocator::NextSlot(int size) const {
  if (size <= 4 && isValid(next4_)) return next4_;
  if (size <= 8 && isValid(next8_)) return next8_;
  if (size <= 16) return next16_;
  UNREACHABLE();
}

int AlignedSlotAllocator::Allocate(int size) {
  // |next16_| should always be "4-slot" aligned.
  DCHECK_EQ(0, next16_ & 3);
  int result = kInvalidSlot;
  if (size <= 4) {
    if (isValid(next4_)) {
      result = next4_;
      next4_ = kInvalidSlot;
    } else if (isValid(next8_)) {
      result = next8_;
      next8_ = kInvalidSlot;
      next4_ = result + 1;
    } else {
      result = next16_;
      next4_ = result + 1;
      next8_ = result + 2;
      next16_ += 4;
    }
  } else if (size <= 8) {
    if (isValid(next8_)) {
      result = next8_;
      next8_ = kInvalidSlot;
    } else {
      result = next16_;
      next8_ = result + 2;
      next16_ += 4;
    }
  } else if (size <= 16) {
    result = next16_;
    next16_ += 4;
  } else {
    // Allocating slots larger than 16 bytes isn't supported.
    UNREACHABLE();
  }
  return result;
}

}  // namespace internal
}  // namespace v8
