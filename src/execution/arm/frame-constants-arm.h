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

// The layout of an EntryFrame is as follows:
//
//  slot      Entry frame
//         +---------------------+-----------------------
// -28     | saved register r4   |
// ...     |        ...          |
// -22     | saved register r10  |
//         |- - - - - - - - - - -|
// -21     |   saved fp (r11)    |
//         |- - - - - - - - - - -|
// -20     |   saved lr (r14)    |
//         |- - - - - - - - - - -|
// -18..19 | saved register d8   |
// ...     |        ...          |
// -4..5   | saved register d15  |
//         |- - - - - - - - - - -|
//  -3     | saved reg r5        |
//         |- - - - - - - - - - -|
//  -2     | saved reg r6        |
//         |- - - - - - - - - - -|
//  -1     | saved reg r7        |
//         |- - - - - - - - - - -|
//   0     |  bad frame pointer  |  <-- frame ptr
//         |   (0xFFF.. FF)      |
//         |- - - - - - - - - - -|
// TODO(solanes): is this point forward also valid for arm?
//   1     | stack frame marker  |
//         |      (ENTRY)        |
//         |- - - - - - - - - - -|
//   2     | stack frame marker  |
//         |        (0)          |
//         |- - - - - - - - - - -|
//   3     |     C entry FP      |
//         |- - - - - - - - - - -|
//   4     |   JS entry frame    |
//         |       marker        |
//         |- - - - - - - - - - -|
//   5     |      padding        |  <-- stack ptr
//    -----+---------------------+-----------------------
class EntryFrameConstants : public AllStatic {
 public:
  // This is the offset to where JSEntry pushes the current value of
  // Isolate::c_entry_fp onto the stack.
  static constexpr int kCallerFPOffset =
      -(StandardFrameConstants::kFixedFrameSizeFromFp + kPointerSize);

  // Stack offsets for arguments passed to JSEntry.
  static constexpr int kArgcOffset = +0 * kSystemPointerSize;
  static constexpr int kArgvOffset = +1 * kSystemPointerSize;

  // TODO(solanes): This number is in register-arm.h
  static constexpr int kNumDoubleCalleeSaved = 8;

  // The following constants are defined so we can static-assert their values
  // near the relevant JSEntry assembly code, not because they're actually very
  // useful.
  static constexpr int kCalleeSavedRegisterBytesPushedBeforeFpLrPair =
      7 * kPointerSize;
  static constexpr int kCalleeSavedRegisterBytesPushedAfterFpLrPair =
      4 * kPointerSize /*r5, r6, r7, scratch(-1)*/ +
      kNumDoubleCalleeSaved * kDoubleSize;

  // These offsets refer to the immediate caller (a native frame), not to the
  // previous JS exit frame like kCallerFPOffset above.
  static constexpr int kDirectCallerPCOffset =
      kCalleeSavedRegisterBytesPushedAfterFpLrPair;
  static constexpr int kDirectCallerFPOffset =
      kDirectCallerPCOffset + 1 * kSystemPointerSize;
  static constexpr int kDirectCallerSPOffset =
      kDirectCallerFPOffset + kCalleeSavedRegisterBytesPushedBeforeFpLrPair +
      1 * kSystemPointerSize;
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
// After pushing the frame type marker, the builtin pushes all Liftoff cache
// registers (see liftoff-assembler-defs.h).
class WasmDebugBreakFrameConstants : public TypedFrameConstants {
 public:
  // {r0, r1, r2, r3, r4, r5, r6, r8, r9}
  static constexpr uint32_t kPushedGpRegs = 0b1101111111;
  // {d0 .. d12}
  static constexpr int kFirstPushedFpReg = 0;
  static constexpr int kLastPushedFpReg = 12;

  static constexpr int kNumPushedGpRegisters =
      base::bits::CountPopulation(kPushedGpRegs);
  static constexpr int kNumPushedFpRegisters =
      kLastPushedFpReg - kFirstPushedFpReg + 1;

  static constexpr int kLastPushedGpRegisterOffset =
      -TypedFrameConstants::kFixedFrameSizeFromFp -
      kSystemPointerSize * kNumPushedGpRegisters;
  static constexpr int kLastPushedFpRegisterOffset =
      kLastPushedGpRegisterOffset - kDoubleSize * kNumPushedFpRegisters;

  // Offsets are fp-relative.
  static int GetPushedGpRegisterOffset(int reg_code) {
    DCHECK_NE(0, kPushedGpRegs & (1 << reg_code));
    uint32_t lower_regs = kPushedGpRegs & ((uint32_t{1} << reg_code) - 1);
    return kLastPushedGpRegisterOffset +
           base::bits::CountPopulation(lower_regs) * kSystemPointerSize;
  }

  static int GetPushedFpRegisterOffset(int reg_code) {
    DCHECK_LE(kFirstPushedFpReg, reg_code);
    DCHECK_GE(kLastPushedFpReg, reg_code);
    return kLastPushedFpRegisterOffset +
           (reg_code - kFirstPushedFpReg) * kDoubleSize;
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_ARM_FRAME_CONSTANTS_ARM_H_
