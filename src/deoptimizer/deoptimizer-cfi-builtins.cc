// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/heap/heap-inl.h"
#include "src/snapshot/embedded/embedded-data.h"

#if V8_ENABLE_WEBASSEMBLY
#include "src/wasm/wasm-engine.h"
#endif

extern "C" {
void Builtins_InterpreterEnterAtBytecode();
void Builtins_InterpreterEnterAtNextBytecode();
void Builtins_ContinueToCodeStubBuiltinWithResult();
void Builtins_ContinueToCodeStubBuiltin();
void Builtins_ContinueToJavaScriptBuiltinWithResult();
void Builtins_ContinueToJavaScriptBuiltin();
void construct_stub_create_deopt_addr();
void construct_stub_invoke_deopt_addr();
void Builtins_BaselineOrInterpreterEnterAtBytecode();
void Builtins_BaselineOrInterpreterEnterAtNextBytecode();
void Builtins_RestartFrameTrampoline();
void Builtins_NotifyDeoptimized();
typedef void (*function_ptr)();
}

namespace v8 {
namespace internal {

extern "C" const uint8_t v8_Default_embedded_blob_code_[];
extern "C" uint32_t v8_Default_embedded_blob_code_size_;

/*
// List of allowed builtin addresses with CallToAdaptShadowStack before starting
// the real function. The starting offset may be different if CET shadow stack
// is enabled.
constexpr function_ptr builtins_with_deopt_helper_offset[] = {
    &Builtins_InterpreterEnterAtBytecode,
    &Builtins_InterpreterEnterAtNextBytecode,
    &Builtins_ContinueToCodeStubBuiltinWithResult,
    &Builtins_ContinueToCodeStubBuiltin,
    &Builtins_ContinueToJavaScriptBuiltinWithResult,
    &Builtins_ContinueToJavaScriptBuiltin,
    &Builtins_BaselineOrInterpreterEnterAtBytecode,
    &Builtins_BaselineOrInterpreterEnterAtNextBytecode,
    &Builtins_RestartFrameTrampoline,
};
// List of allowed builtin label addresses that we can return to in the
// deoptimizer. If CET shadow stack is enabled, we need to subtract
// kAdaptShadowStackOffsetToSubtract from the address.
constexpr function_ptr builtin_labels[] = {
    &construct_stub_create_deopt_addr,
    &construct_stub_invoke_deopt_addr,
};
*/

Address Deoptimizer::IsValidReturnAddress(Address address, Isolate* isolate) {
  /*
  EmbeddedData d = EmbeddedData::FromBlobForPc(isolate, address);
  Address code_start = reinterpret_cast<Address>(d.code());
  Address offset = address - code_start;
  if (offset >= v8_Default_embedded_blob_code_size_) {
#if V8_ENABLE_WEBASSEMBLY
    if (v8_flags.wasm_deopt &&
        wasm::GetWasmCodeManager()->LookupCode(isolate, address) != nullptr) {
      // TODO(42204618): This does not check for the PC being a valid "deopt
      // point" but could be any arbitrary address inside a wasm code object
      // (including pointing into the middle of an instruction).
      return address;
    }
#endif
    CHECK_WITH_MSG(false, "Not allowed return address");
  }
  Address blob_start =
      reinterpret_cast<Address>(v8_Default_embedded_blob_code_);
  Address original_address = blob_start + offset;
  int start_offset = 0;
  int offset_to_subtract = 0;
#ifdef V8_ENABLE_CET_SHADOW_STACK
  offset_to_subtract = kAdaptShadowStackOffsetToSubtract;
  start_offset +=
      isolate->heap()->deopt_pc_offset_after_adapt_shadow_stack().value() -
      offset_to_subtract;
#endif  // V8_ENABLE_CET_SHADOW_STACK
  for (function_ptr builtin : builtins_with_deopt_helper_offset) {
    if (original_address == FUNCTION_ADDR(builtin) + start_offset) {
      return address;
    }
  }
  for (function_ptr label : builtin_labels) {
    if (original_address == FUNCTION_ADDR(label) - offset_to_subtract) {
      return address;
    }
  }
  if (original_address == FUNCTION_ADDR(&Builtins_NotifyDeoptimized))
    return address;

  CHECK_WITH_MSG(false, "Not allowed return address");
  */
  return address;
}

}  // namespace internal
}  // namespace v8
