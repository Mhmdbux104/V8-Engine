// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Push all callee-saved registers to get them on the stack for conservative
// stack scanning.
//
// See asm/x64/push_registers_clang.cc for why the function is not generated
// using clang.

// Do not depend on V8_TARGET_OS_* defines as some embedders may override the
// GN toolchain (e.g. ChromeOS) and not provide them.

// PPC32 ABI source:
// https://refspecs.linuxbase.org/elf/elfspec_ppc.pdf
asm(".globl PushAllRegistersAndIterateStack             \n"
    ".type PushAllRegistersAndIterateStack, %function   \n"
    ".hidden PushAllRegistersAndIterateStack            \n"
    "PushAllRegistersAndIterateStack:                   \n"
    // Push all callee-saved registers.
    // lr, r14 to r31. 76 bytes.
    // The parameter save area shall be allocated by the caller.
    // At anytime, SP (r1) needs to be multiple of 16 (i.e. 16-aligned).
    "  mflr 0                                          \n"
    "  stw 0, 4(1)                                     \n"
    "  stwu 1, -96(1)                                  \n"
    "  stw 14, 24(1)                                   \n"
    "  stw 15, 28(1)                                   \n"
    "  stw 16, 32(1)                                   \n"
    "  stw 17, 36(1)                                   \n"
    "  stw 18, 40(1)                                   \n"
    "  stw 19, 44(1)                                   \n"
    "  stw 20, 48(1)                                   \n"
    "  stw 21, 52(1)                                   \n"
    "  stw 22, 56(1)                                   \n"
    "  stw 23, 60(1)                                   \n"
    "  stw 24, 64(1)                                   \n"
    "  stw 25, 68(1)                                   \n"
    "  stw 26, 72(1)                                   \n"
    "  stw 27, 76(1)                                   \n"
    "  stw 28, 80(1)                                   \n"
    "  stw 29, 84(1)                                   \n"
    "  stw 30, 88(1)                                   \n"
    "  stw 31, 92(1)                                   \n"
    // Pass 1st parameter (r3) unchanged (Stack*).
    // Pass 2nd parameter (r4) unchanged (StackVisitor*).
    // Save 3rd parameter (r5; IterateStackCallback).
    "  mr 6, 5                                         \n"
    // Pass 3rd parameter as sp (stack pointer).
    "  mr 5, 1                                         \n"
    // Call the callback.
    "  mtctr 6                                         \n"
    "  bctrl                                           \n"
    // Discard all the registers.
    "  addi 1, 1, 96                                   \n"
    // Restore lr.
    "  lwz 0, 4(1)                                     \n"
    "  mtlr  0                                         \n"
    "  blr                                             \n");
