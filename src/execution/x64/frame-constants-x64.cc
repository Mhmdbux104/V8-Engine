// Copyright 2010 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if V8_TARGET_ARCH_X64

#include "src/execution/x64/frame-constants-x64.h"

#include "src/codegen/x64/assembler-x64-inl.h"
#include "src/execution/frame-constants.h"
#include "src/execution/frames.h"

namespace v8 {
namespace internal {

Register JavaScriptFrame::fp_register() { return rbp; }
Register JavaScriptFrame::context_register() { return rsi; }
Register JavaScriptFrame::constant_pool_pointer_register() { UNREACHABLE(); }

int UnoptimizedFrameConstants::RegisterStackSlotCount(int register_count) {
  STATIC_ASSERT(InterpreterFrameConstants::kFixedFrameSize % 16 == 8);
  // Frame header size is not 16-bytes aligned, need odd number of slots.
  return RoundDown(register_count, 2) + 1;
  /* return register_count; */
}

int BuiltinContinuationFrameConstants::PaddingSlotCount(int register_count) {
  /* USE(register_count); */
  /* return 0; */
  // Round the total slot count up to a multiple of two, to make the frame a
  // multiple of 16 bytes.
  int slot_count = kFixedSlotCount + register_count;
  int rounded_slot_count = RoundUp(slot_count, 2);
  return rounded_slot_count - slot_count;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_TARGET_ARCH_X64
