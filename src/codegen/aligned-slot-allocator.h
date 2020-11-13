// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODEGEN_ALIGNED_SLOT_ALLOCATOR_H_
#define V8_CODEGEN_ALIGNED_SLOT_ALLOCATOR_H_

#include "src/base/macros.h"
#include "src/base/platform/platform.h"

namespace v8 {
namespace internal {

// An aligned slot allocator. Slots are 4 bytes wide, and can be allocated in
// 1, 2 or 4 slot sizes.
class V8_EXPORT_PRIVATE AlignedSlotAllocator {
 public:
  AlignedSlotAllocator() = default;

  int NextSlot(int size) const;

  int Allocate(int size);

 private:
  static constexpr int kInvalidSlot = -1;

  static bool isValid(int slot) { return slot > kInvalidSlot; }

  int next4_ = kInvalidSlot;
  int next8_ = kInvalidSlot;
  int next16_ = 0;

  DISALLOW_NEW_AND_DELETE()
};

}  // namespace internal
}  // namespace v8

#endif  // V8_CODEGEN_ALIGNED_SLOT_ALLOCATOR_H_
