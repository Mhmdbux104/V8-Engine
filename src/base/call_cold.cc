// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/call_cold.h"

namespace v8::base {

#define PUSH_ALL_REGS            \
  "  sub $0x100, %rsp\n"         \
  "  movupd %xmm0,(%rsp)\n"      \
  "  movupd %xmm1,0x10(%rsp)\n"  \
  "  movupd %xmm2,0x20(%rsp)\n"  \
  "  movupd %xmm3,0x30(%rsp)\n"  \
  "  movupd %xmm4,0x40(%rsp)\n"  \
  "  movupd %xmm5,0x50(%rsp)\n"  \
  "  movupd %xmm6,0x60(%rsp)\n"  \
  "  movupd %xmm7,0x70(%rsp)\n"  \
  "  movupd %xmm8,0x80(%rsp)\n"  \
  "  movupd %xmm9,0x90(%rsp)\n"  \
  "  movupd %xmm10,0xa0(%rsp)\n" \
  "  movupd %xmm11,0xb0(%rsp)\n" \
  "  movupd %xmm12,0xc0(%rsp)\n" \
  "  movupd %xmm13,0xd0(%rsp)\n" \
  "  movupd %xmm14,0xe0(%rsp)\n" \
  "  movupd %xmm15,0xf0(%rsp)\n" \
  "  push %rax\n"                \
  "  push %rcx\n"                \
  "  push %rdx\n"                \
  "  push %rbx\n"                \
  "  push %rsi\n"                \
  "  push %rdi\n"                \
  "  push %r8\n"                 \
  "  push %r9\n"                 \
  "  push %r10\n"                \
  "  push %r11\n"                \
  "  push %r12\n"                \
  "  push %r13\n"                \
  "  push %r14\n"                \
  "  push %r15\n"

#define POP_ALL_REGS             \
  "  pop %r15\n"                 \
  "  pop %r14\n"                 \
  "  pop %r13\n"                 \
  "  pop %r12\n"                 \
  "  pop %r11\n"                 \
  "  pop %r10\n"                 \
  "  pop %r9\n"                  \
  "  pop %r8\n"                  \
  "  pop %rdi\n"                 \
  "  pop %rsi\n"                 \
  "  pop %rbx\n"                 \
  "  pop %rdx\n"                 \
  "  pop %rcx\n"                 \
  "  pop %rax\n"                 \
  "  movupd 0xf0(%rsp),%xmm15\n" \
  "  movupd 0xe0(%rsp),%xmm14\n" \
  "  movupd 0xd0(%rsp),%xmm13\n" \
  "  movupd 0xc0(%rsp),%xmm12\n" \
  "  movupd 0xb0(%rsp),%xmm11\n" \
  "  movupd 0xa0(%rsp),%xmm15\n" \
  "  movupd 0x90(%rsp),%xmm9\n"  \
  "  movupd 0x80(%rsp),%xmm8\n"  \
  "  movupd 0x70(%rsp),%xmm7\n"  \
  "  movupd 0x60(%rsp),%xmm6\n"  \
  "  movupd 0x50(%rsp),%xmm5\n"  \
  "  movupd 0x40(%rsp),%xmm4\n"  \
  "  movupd 0x30(%rsp),%xmm3\n"  \
  "  movupd 0x20(%rsp),%xmm2\n"  \
  "  movupd 0x10(%rsp),%xmm1\n"  \
  "  movupd (%rsp),%xmm0\n"      \
  "  add $0x100, %rsp\n"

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
