// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"

#include "src/api-inl.h"
#include "src/builtins/builtins.h"
#include "src/isolate.h"
#include "src/objects/code-inl.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_stack_unwinder {

void InitializeCodeRange(v8::Isolate* isolate, v8::UnwindState* state) {
  void* code_range_start;
  isolate->GetCodeRange(&code_range_start, &state->code_range.length_in_bytes);
  state->code_range.start = code_range_start;
}

void InitializeEmbeddedCodeRange(v8::Isolate* isolate, v8::UnwindState* state) {
  state->embedded_code_range = isolate->GetEmbeddedCodeRange();
}

void InitializeJSEntryStub(v8::Isolate* isolate, v8::UnwindState* state) {
  state->js_entry_stub = isolate->GetJSEntryStub();
}

TEST(Unwind_FalseForBadState) {
  LocalContext env;

  v8::UnwindState state;  // Fields are intialized to nullptr.
  v8::UnwindResult unwind_result;

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);
}

TEST(Unwind_BuiltinPCInMiddle_Success) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  uintptr_t stack[3];
  stack[0] = reinterpret_cast<uintptr_t>(stack + 2);  // saved FP (rbp).
  stack[1] = 202;  // Return address into C++ code.
  stack[2] = 303;  // The SP points here in the caller's frame.

  state.register_state.sp = stack;
  state.register_state.fp = stack;

  InitializeCodeRange(isolate, &state);
  InitializeEmbeddedCodeRange(isolate, &state);

  // Put the current PC inside of a valid builtin.
  Code* builtin = i_isolate->builtins()->builtin(Builtins::kStringEqual);
  const uintptr_t offset = 40;
  CHECK_LT(offset, builtin->InstructionSize());
  state.register_state.pc =
      reinterpret_cast<void*>(builtin->InstructionStart() + offset);
  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
}

// The unwinder should be able to unwind even if we haven't properly set up the
// current frame, as long as there is another JS frame underneath us (i.e. as
// long as the PC isn't in the JSEntryStub). This test puts the PC at the start
// of a JS builtin and creates a fake JSEntry frame before it on the stack. The
// unwinder should be able to unwind to the C++ frame before the JSEntry frame.
TEST(Unwind_BuiltinPCAtStart_Success) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  const size_t code_length = 40;
  uintptr_t code[code_length] = {0};
  state.code_range.start = code;
  state.code_range.length_in_bytes = code_length * sizeof(uintptr_t);
  InitializeEmbeddedCodeRange(isolate, &state);

  uintptr_t stack[6];
  stack[0] = 101;
  // Return address into JS code. It doesn't matter that this is not actually in
  // the JSEntryStub, because we only check that for the top frame.
  stack[1] = reinterpret_cast<uintptr_t>(code + 10);
  stack[2] = reinterpret_cast<uintptr_t>(stack + 5);  // saved FP (rbp).
  stack[3] = 303;  // Return address into C++ code.
  stack[4] = 404;
  stack[5] = 505;

  state.register_state.sp = stack;
  state.register_state.fp = stack + 2;  // FP to the JSEntry frame.

  // Put the current PC at the start of a valid builtin, so that we are setting
  // up the frame.
  Code* builtin = i_isolate->builtins()->builtin(Builtins::kStringEqual);
  state.register_state.pc =
      reinterpret_cast<void*>(builtin->InstructionStart());

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
  CHECK_EQ(reinterpret_cast<void*>(stack + 5),
           unwind_result.saved_registers.fp);
  CHECK_EQ(reinterpret_cast<void*>(stack + 4),
           unwind_result.saved_registers.sp);
  CHECK_EQ(reinterpret_cast<void*>(303), unwind_result.saved_registers.pc);
}

const char* foo_source = R"(
  function foo(a, b) {
    let x = a * b;
    let y = x ^ b;
    let z = y / a;
    return x + y - z;
  }
  foo(1, 2);
  foo(1, 2);
  %OptimizeFunctionOnNextCall(foo);
  foo(1, 2);
)";

// Check that we can unwind when the pc is within an optimized code object on
// the V8 heap.
TEST(Unwind_CodeObjectPCInMiddle_Success) {
  i::FLAG_allow_natives_syntax = true;
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);
  i::HandleScope scope(i_isolate);

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  uintptr_t stack[3];
  stack[0] = reinterpret_cast<uintptr_t>(stack + 2);  // saved FP (rbp).
  stack[1] = 202;  // Return address into C++ code.
  stack[2] = 303;  // The SP points here in the caller's frame.

  state.register_state.sp = stack;
  state.register_state.fp = stack;

  // Create an on-heap code object. Make sure we run the function so that it is
  // compiled and not just marked for lazy compilation.
  CompileRun(foo_source);
  v8::Local<v8::Function> local_foo = v8::Local<v8::Function>::Cast(
      env.local()->Global()->Get(env.local(), v8_str("foo")).ToLocalChecked());
  i::Handle<i::JSFunction> foo =
      i::Handle<i::JSFunction>::cast(v8::Utils::OpenHandle(*local_foo));

  // Put the current PC inside of the created code object.
  i::AbstractCode* abstract_code = foo->abstract_code();
  // We don't produce optimized code when run with --no-opt.
  if (!abstract_code->IsCode() && i::FLAG_opt == false) return;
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
  InitializeCodeRange(isolate, &state);
  InitializeEmbeddedCodeRange(isolate, &state);

  // Check that the created code is within the code range that we get from the
  // API.
  i::Address start = reinterpret_cast<i::Address>(state.code_range.start);
  CHECK(pc >= start && pc < start + state.code_range.length_in_bytes);

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
}

// If the PC is within the JSEntryStub but we haven't set up the frame yet,
// then we cannot unwind.
TEST(Unwind_JSEntryBeforeFrame_Fail) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  const size_t code_length = 40;
  uintptr_t code[code_length] = {0};
  state.code_range.start = code;
  state.code_range.length_in_bytes = code_length * sizeof(uintptr_t);
  InitializeEmbeddedCodeRange(isolate, &state);

  // Pretend that it takes 5 instructions to set up the frame in JSEntryStub.
  state.js_entry_stub.code.start = code + 10;
  state.js_entry_stub.code.length_in_bytes = 10 * sizeof(uintptr_t);
  // state.js_entry_stub.safe_offset_in_bytes = 5 * sizeof(uintptr_t);

  uintptr_t stack[10];
  stack[0] = 101;
  stack[1] = 111;
  stack[2] = 121;
  stack[3] = 131;
  stack[4] = 141;
  stack[5] = 151;
  stack[6] = 100;  // Return address into C++ code.
  stack[7] = 303;  // The SP points here in the caller's frame.
  stack[8] = 404;
  stack[9] = 505;

  state.register_state.sp = stack + 5;
  state.register_state.fp = stack + 9;

  // Put the current PC inside of the JSEntryStub, before the frame is set up.
  state.register_state.pc = code + 12;
  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);

  // Change the PC to a few instructions later, after the frame is set up.
  state.register_state.pc = code + 16;
  v8::Unwinder::UnwindV8Frames(state, &unwind_result);
  // TODO(petermarshall): More precisely check position within the JSEntryStub
  // rather than just assuming the frame is unreadable.
  CHECK_EQ(false, unwind_result.unwound);
}

TEST(Unwind_OneJSFrame_Success) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  // Use a fake code range so that we can initialize it to 0s.
  const size_t code_length = 40;
  uintptr_t code[code_length] = {0};
  state.code_range.start = code;
  state.code_range.length_in_bytes = code_length * sizeof(uintptr_t);
  InitializeEmbeddedCodeRange(isolate, &state);

  // Our fake stack has two frames - one C++ frame and one JS frame (on top).
  // The stack grows from high addresses to low addresses.
  uintptr_t stack[10];
  stack[0] = 101;
  stack[1] = 111;
  stack[2] = 121;
  stack[3] = 131;
  stack[4] = 141;
  stack[5] = reinterpret_cast<uintptr_t>(stack + 9);  // saved FP (rbp).
  stack[6] = 100;  // Return address into C++ code.
  stack[7] = 303;  // The SP points here in the caller's frame.
  stack[8] = 404;
  stack[9] = 505;

  state.register_state.sp = stack;
  state.register_state.fp = stack + 5;

  // Put the current PC inside of the code range so it looks valid.
  state.register_state.pc = code + 30;

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
  CHECK_EQ(reinterpret_cast<void*>(stack + 9),
           unwind_result.saved_registers.fp);
  CHECK_EQ(reinterpret_cast<void*>(stack + 7),
           unwind_result.saved_registers.sp);
  CHECK_EQ(reinterpret_cast<void*>(100), unwind_result.saved_registers.pc);
}

// Creates a fake stack with two JS frames on top of a C++ frame and checks that
// the unwinder correctly unwinds past the JS frames and returns the C++ frame's
// details.
TEST(Unwind_TwoJSFrames_Success) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  // Use a fake code range so that we can initialize it to 0s.
  const size_t code_length = 40;
  uintptr_t code[code_length] = {0};
  state.code_range.start = code;
  state.code_range.length_in_bytes = code_length * sizeof(uintptr_t);
  InitializeEmbeddedCodeRange(isolate, &state);

  // Our fake stack has three frames - one C++ frame and two JS frames (on top).
  // The stack grows from high addresses to low addresses.
  uintptr_t stack[10];
  stack[0] = 101;
  stack[1] = 111;
  stack[2] = reinterpret_cast<uintptr_t>(stack + 5);  // saved FP (rbp).
  // The fake return address is in the JS code range.
  stack[3] = reinterpret_cast<uintptr_t>(code + 10);
  stack[4] = 141;
  stack[5] = reinterpret_cast<uintptr_t>(stack + 9);  // saved FP (rbp).
  stack[6] = 100;  // Return address into C++ code.
  stack[7] = 303;  // The SP points here in the caller's frame.
  stack[8] = 404;
  stack[9] = 505;

  state.register_state.sp = stack;
  state.register_state.fp = stack + 2;

  // Put the current PC inside of the code range so it looks valid.
  state.register_state.pc = code + 30;

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(true, unwind_result.unwound);
  CHECK_EQ(reinterpret_cast<void*>(stack + 9),
           unwind_result.saved_registers.fp);
  CHECK_EQ(reinterpret_cast<void*>(stack + 7),
           unwind_result.saved_registers.sp);
  CHECK_EQ(reinterpret_cast<void*>(100), unwind_result.saved_registers.pc);
}

// If the PC is in the JSEntryStub then the frame might not be set up correctly,
// meaning we can't unwind the stack properly.
TEST(Unwind_JSEntryStub_Fail) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  v8::UnwindState state;
  v8::UnwindResult unwind_result;

  InitializeCodeRange(isolate, &state);
  InitializeEmbeddedCodeRange(isolate, &state);
  InitializeJSEntryStub(isolate, &state);

  i::Code* js_entry = i_isolate->heap()->js_entry_code();
  i::byte* start = reinterpret_cast<byte*>(js_entry->InstructionStart());
  state.register_state.pc = start + 10;

  v8::Unwinder::UnwindV8Frames(state, &unwind_result);

  CHECK_EQ(false, unwind_result.unwound);
}

}  // namespace test_stack_unwinder
}  // namespace internal
}  // namespace v8
