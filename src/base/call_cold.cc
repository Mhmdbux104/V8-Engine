// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/call_cold.h"

namespace v8::base {

#define PUSH_ALL_REGS \
  "  push %rax\n"     \
  "  push %rcx\n"     \
  "  push %rdx\n"     \
  "  push %rbx\n"     \
  "  push %rsi\n"     \
  "  push %rdi\n"     \
  "  push %r8\n"      \
  "  push %r9\n"      \
  "  push %r10\n"     \
  "  push %r11\n"     \
  "  push %r12\n"     \
  "  push %r13\n"     \
  "  push %r14\n"     \
  "  push %r15\n"

#define POP_ALL_REGS \
  "  pop %r15\n"     \
  "  pop %r14\n"     \
  "  pop %r13\n"     \
  "  pop %r12\n"     \
  "  pop %r11\n"     \
  "  pop %r10\n"     \
  "  pop %r9\n"      \
  "  pop %r8\n"      \
  "  pop %rdi\n"     \
  "  pop %rsi\n"     \
  "  pop %rbx\n"     \
  "  pop %rdx\n"     \
  "  pop %rcx\n"     \
  "  pop %rax\n"

#if V8_HOST_ARCH_X64 && (defined(__clang__) || defined(__GNUC__))
asm(".globl v8_base_call_cold\n"
    "v8_base_call_cold:\n"
    "  push %rbp\n"
    "  mov %rsp, %rbp\n"
    // Push (and later pop) *all* registers (caller and callee saved). The
    // compiler does not even know that it is executing a call, so we can not
    // clobber any register, not even parameter registers.
    // Allocate 16*16 bytes for xmm1-xmm15, GP registers are pushed on top.
    PUSH_ALL_REGS
#ifdef V8_OS_WIN
    // We cannot specify the r8 register for inline assembly input, so we
    // receive the potential third argument in rsi and mov it to r8 here.
    // If we had less than three arguments we just execute this mov anyway.
    "  mov %rsi, %r8\n"
#endif
    "  call *%rax\n"
    // Now pop all registers. We have no return value, so we do not need to
    // preserve %rax.
    POP_ALL_REGS
    "  pop %rbp\n"
    "  ret");
#endif

}  // namespace v8::base
