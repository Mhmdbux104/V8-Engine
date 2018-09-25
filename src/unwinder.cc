// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "src/frame-constants.h"
#include "src/globals.h"

namespace v8 {

namespace {

bool PCIsInCodeRange(const v8::MemoryRange& code_range, void* pc) {
  // Given that the length of the memory range is in bytes and it is not
  // necessarily aligned, we need to do the pointer arithmetic in byte* here.
  const i::byte* pc_as_byte = reinterpret_cast<i::byte*>(pc);
  const i::byte* start = reinterpret_cast<const i::byte*>(code_range.start);
  const i::byte* end = start + code_range.length_in_bytes;
  return pc_as_byte >= start && pc_as_byte < end;
}

bool PCIsInV8(const v8::MemoryRange& code_range,
              const v8::MemoryRange& embedded_code_range, void* pc) {
  return pc && (PCIsInCodeRange(code_range, pc) ||
                PCIsInCodeRange(embedded_code_range, pc));
}

bool IsInUnsafeJSEntryRange(const v8::JSEntryStub& js_entry_stub, void* pc) {
  if (!PCIsInCodeRange(js_entry_stub.code, pc)) return false;
  // MemoryRange frame_setup_range = {js_entry_stub.code.start,
  //                                  js_entry_stub.safe_offset_start_in_bytes};
  // MemoryRange frame_teardown_range = {
  //     js_entry_stub.code.start + js_entry_stub.safe_offset_start_in_bytes,
  //     js_entry_stub.safe_section_length_in_bytes};
  // return PCIsInCodeRange(frame_setup_range, pc) ||
  //        PCIsInCodeRange(frame_teardown_range, pc);

  // TODO(petermarshall): We can be more precise by checking whether we are
  // in the JSEntryStub but after frame setup and before frame teardown, in
  // which case we are safe to unwind the stack. For now, we bail out if the PC
  // is anywhere within the JSEntryStub.
  return true;
}

i::Address Load(i::Address address) {
  return *reinterpret_cast<i::Address*>(address);
}

i::Address GetReturnAddressFromFP(i::Address fp) {
  return Load(fp + i::CommonFrameConstants::kCallerPCOffset);
}

i::Address GetCallerFPFromFP(i::Address fp) {
  return Load(fp + i::CommonFrameConstants::kCallerFPOffset);
}

i::Address GetCallerSPFromFP(i::Address fp) {
  return fp + i::CommonFrameConstants::kCallerSPOffset;
}

}  // namespace

void Unwinder::UnwindV8Frames(const v8::UnwindState& state,
                              v8::UnwindResult* unwind_result) {
  void* pc = state.register_state.pc;
  if (::v8::PCIsInV8(state.code_range, state.embedded_code_range, pc) &&
      !IsInUnsafeJSEntryRange(state.js_entry_stub, pc)) {
    i::Address current_fp =
        reinterpret_cast<i::Address>(state.register_state.fp);

    // Peek at the return address that the caller pushed. If it's in V8, then we
    // assume the caller frame is a JS frame and continue to unwind.
    i::Address next_pc = GetReturnAddressFromFP(current_fp);
    while (::v8::PCIsInV8(state.code_range, state.embedded_code_range,
                          reinterpret_cast<void*>(next_pc))) {
      current_fp = GetCallerFPFromFP(current_fp);
      next_pc = GetReturnAddressFromFP(current_fp);
    }

    unwind_result->saved_registers.rsp = GetCallerSPFromFP(current_fp);
    unwind_result->saved_registers.rbp = GetCallerFPFromFP(current_fp);
    unwind_result->saved_registers.rip = next_pc;
    unwind_result->unwound = true;
  } else {
    unwind_result->unwound = false;
  }
}

bool Unwinder::PCIsInV8(const v8::UnwindState& state) {
  return ::v8::PCIsInV8(state.code_range, state.embedded_code_range,
                        state.register_state.pc);
}

}  // namespace v8
