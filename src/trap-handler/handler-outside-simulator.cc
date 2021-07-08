// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8config.h"
#include "src/trap-handler/trap-handler-simulator.h"

asm(
    // Define the ProbeMemory function declared in trap-handler-simulators.h.
    ".pushsection .text                             \n"
#ifdef __APPLE__
    ".globl _ProbeMemory                            \n"
    ".private_extern _ProbeMemory                   \n"
    ".globl _v8_probe_memory_address                \n"
    ".private_extern _v8_probe_memory_address       \n"
    ".globl _v8_probe_memory_continuation           \n"
    ".private_extern _v8_probe_memory_continuation  \n"
    "_ProbeMemory:                                  \n"
#else   // !__APPLE__
    ".globl ProbeMemory                             \n"
    ".type ProbeMemory, %function                   \n"
    ".globl v8_probe_memory_address                 \n"
    ".globl v8_probe_memory_continuation            \n"
    "ProbeMemory:                                   \n"
#endif  // !__APPLE__
    // First parameter (address) passed in %rcx on Windows, %rdi on other
    // systems.
    // The second parameter (pc) is but unused here. It is read by the trap
    // handler instead.
    "v8_probe_memory_address:                       \n"
#if V8_OS_WIN
    "  movb (%rcx), %al                             \n"
#else
    "  movb (%rdi), %al                             \n"
#endif
    // Return 0 on success.
    "  xorl %eax, %eax                              \n"
    "v8_probe_memory_continuation:                  \n"
    // If the trap handler continues here, it wrote the landing pad in %rax.
    "  ret                                          \n"
    ".popsection                                    \n");
