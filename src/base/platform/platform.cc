// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/platform.h"

#include "src/base/base-export.h"
#include "src/base/logging.h"

namespace v8 {
namespace base {

namespace {

// A pointer to current thread's stack beginning.
thread_local void* thread_stack_start = nullptr;

}  // namespace

// static
Stack::StackSlot Stack::GetStackStartUnchecked() {
  if (!thread_stack_start) {
    thread_stack_start = ObtainCurrentThreadStackStart();
  }
  return thread_stack_start;
}

// static
Stack::StackSlot Stack::GetStackStart() { return GetStackStartUnchecked(); }

// static
int OS::GetCurrentThreadId() {
  static thread_local int id = GetCurrentThreadIdInternal();
  return id;
}

namespace {

static constexpr unsigned int kMaxFramesToTry = 10;

// Using initial frame index 1 because this method is only called after index 0
// already failed.
template <unsigned int FrameIndex = 1>
V8_INLINE Stack::StackSlot FindFrameAdressForOnStackAddress(
    void* on_stack_address) {
  // Calling `__builtin_frame_address` with non-zero arguments can be unsafe.
  // The following pragmas disable the warning.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wframe-address"
  void* frame_address = __builtin_frame_address(FrameIndex);
#pragma GCC diagnostic pop
  if (on_stack_address < frame_address) {
    return frame_address;
  }
  if constexpr (FrameIndex < kMaxFramesToTry) {
    return FindFrameAdressForOnStackAddress<FrameIndex + 1>(on_stack_address);
  }
  // Reaching this `UNREACHABLE()` means the frame containing the
  // `on_stack_address` wasn't one of the first `kMaxFramesToTry` frames. Since
  // `on_stack_address` is on stack, `kMaxFramesToTry` likely needs to be
  // increased.
  UNREACHABLE();
}

}  // namespace

// static
Stack::StackSlot Stack::GetFrameAddressForAddress(void* on_stack_address) {
  DCHECK_LE(on_stack_address, GetStackStart());
  DCHECK_LE(GetCurrentStackPosition(), on_stack_address);
#if V8_CC_MSVC
  UNIMPLEMENTED();
#else
  return FindFrameAdressForOnStackAddress(on_stack_address);
#endif
}

}  // namespace base
}  // namespace v8
