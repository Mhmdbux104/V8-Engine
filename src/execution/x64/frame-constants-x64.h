// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_X64_FRAME_CONSTANTS_X64_H_
#define V8_EXECUTION_X64_FRAME_CONSTANTS_X64_H_

#include "src/base/macros.h"
#include "src/execution/frame-constants.h"

namespace v8 {
namespace internal {

class EntryFrameConstants : public AllStatic {
 public:
#ifdef V8_TARGET_OS_WIN
  static constexpr int kCalleeSaveXMMRegisters = 10;
  static constexpr int kXMMRegisterSize = 16;
  static constexpr int kXMMRegistersBlockSize =
      kXMMRegisterSize * kCalleeSaveXMMRegisters;

  // This is the offset to where JSEntry pushes the current value of
  // Isolate::c_entry_fp onto the stack.
  // On x64, there are 7 pushq() and 3 Push() calls between setting up rbp and
  // pushing the c_entry_fp, plus we manually allocate kXMMRegistersBlockSize
  // bytes on the stack.
  static constexpr int kCallerFPOffset = -3 * kSystemPointerSize +
                                         -7 * kSystemPointerSize -
                                         kXMMRegistersBlockSize;

  // Stack offsets for arguments passed to JSEntry.
  static constexpr int kArgcOffset = 6 * kSystemPointerSize;
  static constexpr int kArgvOffset = 7 * kSystemPointerSize;
#else
  // This is the offset to where JSEntry pushes the current value of
  // Isolate::c_entry_fp onto the stack.
  // On x64, there are 5 pushq() and 3 Push() calls between setting up rbp and
  // pushing the c_entry_fp.
  static constexpr int kCallerFPOffset =
      -3 * kSystemPointerSize + -5 * kSystemPointerSize;
#endif
};

class WasmCompileLazyFrameConstants : public TypedFrameConstants {
 public:
  static constexpr int kNumberOfSavedGpParamRegs = 6;
  static constexpr int kNumberOfSavedFpParamRegs = 6;

  // FP-relative.
  static constexpr int kWasmInstanceOffset = TYPED_FRAME_PUSHED_VALUE_OFFSET(0);
  static constexpr int kFixedFrameSizeFromFp =
      TypedFrameConstants::kFixedFrameSizeFromFp +
      kNumberOfSavedGpParamRegs * kSystemPointerSize +
      kNumberOfSavedFpParamRegs * kSimd128Size;
};

// Frame constructed by the {WasmDebugBreak} builtin.
// After pushing the frame type marker, the builtin pushes all gp and fp
// parameter registers (see wasm-linkage.h).
class WasmDebugBreakFrameConstants : public TypedFrameConstants {
 public:
  static constexpr int kNumPushedGpRegisters = 6;
  static constexpr int kNumPushedFpRegisters = 6;

  static constexpr int kFirstPushedGpRegisterOffset =
      TypedFrameConstants::kFirstPushedFrameValueOffset;
  static constexpr int kFirstPushedFpRegisterOffset =
      kFirstPushedGpRegisterOffset - kSystemPointerSize * kNumPushedGpRegisters;

  template <int N>
  static int GetOffsetInList(const int (&list)[N], int value) {
    for (int idx = 0; idx < N; ++idx) {
      if (list[idx] == value) return idx;
    }
    UNREACHABLE();
  }

  // Offsets are fp-relative.
  static int GetPushedGpRegisterOffset(int reg_code) {
    // {rsi, rax, rdx, rcx, rbx, r9}
    static constexpr int kPushedGpRegisterCodes[] = {6, 0, 2, 1, 3, 9};
    STATIC_ASSERT(arraysize(kPushedGpRegisterCodes) == kNumPushedGpRegisters);

    int offset = GetOffsetInList(kPushedGpRegisterCodes, reg_code);
    return kFirstPushedGpRegisterOffset - offset * kSystemPointerSize;
  }

  static int GetPushedFpRegisterOffset(int reg_code) {
    // {xmm1, xmm2, xmm3, xmm4, xmm5, xmm6}
    static constexpr int kPushedFpRegisterCodes[] = {1, 2, 3, 4, 5, 6};
    STATIC_ASSERT(arraysize(kPushedFpRegisterCodes) == kNumPushedFpRegisters);

    int offset = GetOffsetInList(kPushedFpRegisterCodes, reg_code);
    return kFirstPushedFpRegisterOffset - offset * kSimd128Size;
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_X64_FRAME_CONSTANTS_X64_H_
