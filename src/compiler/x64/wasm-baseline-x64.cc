// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/x64/wasm-baseline-x64.h"

#include "src/assembler.h"
#include "src/compiler/wasm-baseline.h"
#include "src/wasm/wasm-opcodes.h"

using namespace v8::internal;
using namespace v8::internal::compiler;
using namespace v8::internal::wasm;

#define __ masm_.

void WasmBaselineCompiler::LoadConstant(Register reg, WasmValue value) {
  switch (value.type()) {
    case kWasmI32:
      if (value.to_i32() == 0) {
        __ xorl(reg, reg);
      } else {
        __ movl(reg, Immediate(value.to_i32()));
      }
      break;
    default:
      UNIMPLEMENTED();
  }
}

void WasmBaselineCompiler::emit_i32_add(Register dst, Register lhs, Register rhs) {
  if (lhs.code() != dst.code()) {
    __ leal(dst, Operand(lhs, rhs, times_1, 0));
  } else {
    __ addl(dst, rhs);
  }
}

void WasmBaselineCompiler::emit_i32_sub(Register dst, Register lhs, Register rhs) {
  if (lhs.code() != dst.code()) {
    __ movl(dst, lhs);
  }
  __ subl(dst, rhs);
}
