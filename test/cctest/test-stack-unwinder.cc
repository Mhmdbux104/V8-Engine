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

}  // namespace test_stack_unwinder
}  // namespace internal
}  // namespace v8
