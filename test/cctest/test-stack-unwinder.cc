// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"

#include "src/api-inl.h"
#include "src/builtins/builtins.h"
#include "src/isolate.h"
#include "src/objects/code-inl.h"
#include "test/cctest/cctest.h"

// TODO(me): remove
// #include "include/v8-profiler.h"

namespace v8 {
namespace internal {
namespace test_stack_unwinder {

TEST(Unwind_FalseForBadState) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::UnwindState state;  // Fields are intialized to nullptr.
  v8::UnwindResult unwind_result;

  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);
}

TEST(Unwind_BuiltinPCInMiddle_Success) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  v8::UnwindState state;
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

  state.register_state.sp = stack + 15;
  state.register_state.fp = stack + 10;

  isolate->GetCodeRange(&state.code_range.start, &state.code_range.length);

  // Put the current PC inside of a valid builtin.
  Code* builtin = i_isolate->builtins()->builtin(Builtins::kStringEqual);
  const uintptr_t offset = 40;
  CHECK_LT(offset, builtin->InstructionSize());
  state.register_state.pc =
      reinterpret_cast<void*>(builtin->InstructionStart() + offset);
  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
}

// The unwinder should detect when we are setting up or tearing down a frame and
// return an empty result. This is because we can't properly unwind the stack
// during setup/teardown.
TEST(Unwind_BuiltinPCAtStart_Fail) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  uintptr_t stack[20];
  state.register_state.sp = stack + 15;
  state.register_state.fp = stack + 10;

  isolate->GetCodeRange(&state.code_range.start, &state.code_range.length);

  // Put the current PC at the start of a valid builtin, so that we are setting
  // up the frame.
  Code* builtin = i_isolate->builtins()->builtin(Builtins::kStringEqual);
  state.register_state.pc =
      reinterpret_cast<void*>(builtin->InstructionStart());

  // Check that the builtin does start with `push %rbp`, which is part of the
  // pattern that the unwinder will look for.
  byte instruction = *(reinterpret_cast<i::byte*>(builtin->InstructionStart()));
  CHECK_EQ(0x55, instruction);

  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);
}

const char* foo_source = R"(
  function foo(a, b) {
    let x = a * b;
    let y = x ^ b;
    let z = y / a;
    return a + b;
  }
  foo(1, 2);
  foo(1, 2);
  %OptimizeFunctionOnNextCall(foo);
  foo(1, 2);
)";

TEST(Unwind_CodeObjectPCInMiddle_Success) {
  i::FLAG_allow_natives_syntax = true;
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);
  i::HandleScope scope(i_isolate);

  v8::UnwindState state;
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

  state.register_state.sp = stack + 15;
  state.register_state.fp = stack + 10;

  // Create an on-heap code object. Make sure we run the function so that it is
  // compiled and not just marked for lazy compilation.
  CompileRun(foo_source);
  v8::Local<v8::Function> local_foo = v8::Local<v8::Function>::Cast(
      env.local()->Global()->Get(env.local(), v8_str("foo")).ToLocalChecked());
  i::Handle<i::JSFunction> foo =
      i::Handle<i::JSFunction>::cast(v8::Utils::OpenHandle(*local_foo));

  // Put the current PC inside of the created code object.
  i::AbstractCode* abstract_code = foo->abstract_code();
  CHECK(abstract_code->IsCode());
  i::Code* code = abstract_code->GetCode();
  // We don't want the offset too early or it could be the `push rbp`
  // instruction (which is not at the start of generated code, because the lazy
  // deopt check happens before frame setup).
  const uintptr_t offset = code->InstructionSize() - 20;
  CHECK_LT(offset, code->InstructionSize());
  i::Address pc = code->InstructionStart() + offset;
  state.register_state.pc = reinterpret_cast<void*>(pc);

  // Store the code range after we create the code object.
  isolate->GetCodeRange(&state.code_range.start, &state.code_range.length);

  // Check that the created code is within the code range that we get from the
  // API.
  i::Address start = reinterpret_cast<i::Address>(state.code_range.start);
  CHECK(pc >= start && pc < start + state.code_range.length);

  isolate->UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
}

}  // namespace test_stack_unwinder
}  // namespace internal
}  // namespace v8
