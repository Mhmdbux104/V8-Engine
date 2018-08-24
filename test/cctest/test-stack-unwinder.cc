// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/v8.h"

#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_stack_unwinder {

TEST(Unwind_FalseForBadState) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::RegisterState state;  // Fields are intialized to nullptr.
  v8::UnwindResult unwind_result;

  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);
}

TEST(Unwind_SimpleBuiltin) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::RegisterState state;  // Fields are intialized to nullptr.
  v8::UnwindResult unwind_result;

  uintptr_t stack[20];
  // Begin our fake JS Entry frame.
  stack[5] = reinterpret_cast<uintptr_t>(stack);  // saved rbp (frame pointer)
  stack[6] = 202;
  stack[7] = 303;
  stack[8] = 404;
  stack[8] = 505;
  stack[9] = 606;
  stack[10] = reinterpret_cast<uintptr_t>(stack + 5);

  state.pc = reinterpret_cast<void*>(0x12345678);
  state.sp = stack + 15;
  state.fp = stack + 10;

  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
  CHECK_EQ(stack,
           reinterpret_cast<uintptr_t*>(unwind_result.saved_registers.rbp));
  CHECK_EQ(stack,
           reinterpret_cast<uintptr_t*>(unwind_result.cpp_frame_pointer));
}

}  // namespace test_stack_unwinder
}  // namespace internal
}  // namespace v8
