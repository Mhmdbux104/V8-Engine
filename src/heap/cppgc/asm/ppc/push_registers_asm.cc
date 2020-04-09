// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Push all callee-saved registers to get them on the stack for conservative
// stack scanning.
//
// See asm/x64/push_registers_clang.cc for why the function is not generated
// using clang.

// Do not depend on V8_TARGET_OS_* defines as some embedders may override the
// GN toolchain (e.g. ChromeOS) and not provide them.

// PPC ABI source:
// http://refspecs.linuxfoundation.org/ELF/ppc64/PPC-elf64abi.html
asm(
#if defined(_AIX)
    ".globl .PushAllRegistersAndIterateStack, hidden    \n"
    ".PushAllRegistersAndIterateStack:                  \n"
#else
    ".globl PushAllRegistersAndIterateStack             \n"
    ".hidden PushAllRegistersAndIterateStack            \n"
    "PushAllRegistersAndIterateStack:                   \n"
#endif
    // Push all callee-saved registers.
    // lr, TOC pointer, r16 to r31.
    "  mflr 0                                          \n"
    "  addi 1, 1, -160                                 \n"
    "  std 0, 0(1)                                     \n"
    "  std 2, 8(1)                                     \n"
    "  std 14, 16(1)                                   \n"
    "  std 15, 24(1)                                   \n"
    "  std 16, 32(1)                                   \n"
    "  std 17, 40(1)                                   \n"
    "  std 18, 48(1)                                   \n"
    "  std 19, 56(1)                                   \n"
    "  std 20, 64(1)                                   \n"
    "  std 21, 72(1)                                   \n"
    "  std 22, 80(1)                                   \n"
    "  std 23, 88(1)                                   \n"
    "  std 24, 96(1)                                   \n"
    "  std 25, 104(1)                                  \n"
    "  std 26, 112(1)                                  \n"
    "  std 27, 120(1)                                  \n"
    "  std 28, 128(1)                                  \n"
    "  std 29, 136(1)                                  \n"
    "  std 30, 144(1)                                  \n"
    "  std 31, 152(1)                                  \n"
    // Pass 1st parameter (r3) unchanged (Stack*).
    // Pass 2nd parameter (r4) unchanged (StackVisitor*).
    // Save 3rd parameter (r5); IterateStackCallback).
    "  mr 6, 5                                         \n"
#if defined(_AIX)
    // AIX uses function decorators, which means that
    // pointers to functions do not point to code, but
    // instead point to metadata about them, hence
    // need to dereference.
    "  ld 6, 0(6)                                       \n"
#endif
    // Pass 3rd parameter as sp (stack pointer).
    "  mr 5, 1                                         \n"
    // The parameter save area shall be allocated by the caller.
    "  addi 1, 1, -64                                  \n"
    // Call the callback.
    "  mtctr 6                                         \n"
    "  bctrl                                           \n"
    "  addi 1, 1, 64                                   \n"
    // Restore lr.
    "  ld 0, 0(1)                                      \n"
    "  mtlr 0                                          \n"
    // Restore TOC pointer.
    "  ld 2, 8(1)                                      \n"
    // Discard all the registers.
    "  addi 1, 1, 160                                  \n"
    "  blr                                             \n");
