// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_IA32_FRAME_CONSTANTS_IA32_H_
#define V8_EXECUTION_IA32_FRAME_CONSTANTS_IA32_H_

#include "src/base/macros.h"
#include "src/execution/frame-constants.h"

namespace v8 {
namespace internal {

class EntryFrameConstants : public AllStatic {
 public:
  // This is the offset to where JSEntry pushes the current value of
  // Isolate::c_entry_fp onto the stack.
  static constexpr int kCallerFPOffset = -6 * kSystemPointerSize;

  // EntryFrame is used by JSEntry, JSConstructEntry and JSRunMicrotasksEntry.
  // All of them take |root_register_value| as the first parameter.
  static constexpr int kRootRegisterValueOffset = +2 * kSystemPointerSize;

  // Rest of parameters passed to JSEntry and JSConstructEntry.
  static constexpr int kNewTargetArgOffset = +3 * kSystemPointerSize;
  static constexpr int kFunctionArgOffset = +4 * kSystemPointerSize;
  static constexpr int kReceiverArgOffset = +5 * kSystemPointerSize;
  static constexpr int kArgcOffset = +6 * kSystemPointerSize;
  static constexpr int kArgvOffset = +7 * kSystemPointerSize;

  // Rest of parameters passed to JSRunMicrotasksEntry.
  static constexpr int kMicrotaskQueueArgOffset = +3 * kSystemPointerSize;
};

class WasmCompileLazyFrameConstants : public TypedFrameConstants {
 public:
  static constexpr int kNumberOfSavedGpParamRegs = 4;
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
  static constexpr int kNumPushedGpRegisters = 4;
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
    // {esi, eax, edx, ecx}
    static constexpr int kPushedGpRegisterCodes[] = {6, 0, 2, 1};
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

#endif  // V8_EXECUTION_IA32_FRAME_CONSTANTS_IA32_H_
