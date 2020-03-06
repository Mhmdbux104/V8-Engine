// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_ARM_FRAME_CONSTANTS_ARM_H_
#define V8_EXECUTION_ARM_FRAME_CONSTANTS_ARM_H_

#include "src/base/bits.h"
#include "src/base/macros.h"
#include "src/execution/frame-constants.h"

namespace v8 {
namespace internal {

class EntryFrameConstants : public AllStatic {
 public:
  // This is the offset to where JSEntry pushes the current value of
  // Isolate::c_entry_fp onto the stack.
  static constexpr int kCallerFPOffset =
      -(StandardFrameConstants::kFixedFrameSizeFromFp + kPointerSize);

  // Stack offsets for arguments passed to JSEntry.
  static constexpr int kArgcOffset = +0 * kSystemPointerSize;
  static constexpr int kArgvOffset = +1 * kSystemPointerSize;
};

class WasmCompileLazyFrameConstants : public TypedFrameConstants {
 public:
  static constexpr int kNumberOfSavedGpParamRegs = 4;
  static constexpr int kNumberOfSavedFpParamRegs = 8;

  // FP-relative.
  static constexpr int kWasmInstanceOffset = TYPED_FRAME_PUSHED_VALUE_OFFSET(0);
  static constexpr int kFixedFrameSizeFromFp =
      TypedFrameConstants::kFixedFrameSizeFromFp +
      kNumberOfSavedGpParamRegs * kPointerSize +
      kNumberOfSavedFpParamRegs * kDoubleSize;
};

// Frame constructed by the {WasmDebugBreak} builtin.
// After pushing the frame type marker, the builtin pushes all gp and fp
// parameter registers (see wasm-linkage.h).
class WasmDebugBreakFrameConstants : public TypedFrameConstants {
 public:
  // {r0, r2, r3, r6}
  static constexpr uint32_t kPushedGpRegs = 0b01001101;
  // {d0, d1, d2, d3, d4, d5, d6, d7}
  static constexpr uint32_t kPushedFpRegs = 0b11111111;

  static constexpr int kFirstPushedGpRegisterOffset =
      TypedFrameConstants::kFirstPushedFrameValueOffset -
      kSystemPointerSize * (base::bits::CountPopulation(kPushedGpRegs) - 1);
  static constexpr int kFirstPushedFpRegisterOffset =
      kFirstPushedGpRegisterOffset - kSystemPointerSize -
      kDoubleSize * base::bits::CountPopulation(kPushedFpRegs);

  static int GetOffsetInList(uint32_t list, int reg_code) {
    DCHECK_NE(0, list & (1 << reg_code));
    uint32_t lower_mask = (uint32_t{1} << reg_code) - 1;
    return base::bits::CountPopulation(list & lower_mask);
  }

  // Offsets are fp-relative.
  static int GetPushedGpRegisterOffset(int reg_code) {
    int offset = GetOffsetInList(kPushedGpRegs, reg_code);
    return kFirstPushedGpRegisterOffset + offset * kSystemPointerSize;
  }

  static int GetPushedFpRegisterOffset(int reg_code) {
    int offset = GetOffsetInList(kPushedFpRegs, reg_code);
    return kFirstPushedFpRegisterOffset + offset * kDoubleSize;
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_ARM_FRAME_CONSTANTS_ARM_H_
