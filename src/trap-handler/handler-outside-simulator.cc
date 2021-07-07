// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/trap-handler/trap-handler-simulator.h"

asm(
// Define the ProbeMemory function declared in trap-handler-simulators.h.
#ifdef __APPLE__
    ".globl _ProbeMemory                            \n"
    ".private_extern _ProbeMemory                   \n"
    ".globl _probe_memory_address                   \n"
    ".private_extern _probe_memory_address          \n"
    ".globl _probe_memory_continuation              \n"
    ".private_extern _probe_memory_continuation     \n"
    "_ProbeMemory:                                  \n"
#else   // __APPLE__
    ".globl ProbeMemory                             \n"
    ".type ProbeMemory, %function                   \n"
    ".globl probe_memory_address                    \n"
    ".globl probe_memory_continuation               \n"
    "ProbeMemory:                                   \n"
#endif  // __APPLE__
    // First parameter (address) passed in %rdi.
    // Second parameter (pc) passed in %rsi, but unused here. It is read by the
    // trap handler though. Maintain proper frame pointer for debugging.
    "  push %rbp                                    \n"
    "  mov %rsp, %rbp                               \n"
    "probe_memory_address:                          \n"
    "  movb (%rdi), %al                             \n"
    // Return 0 on success.
    "  xorl %eax, %eax                              \n"
    "probe_memory_continuation:                     \n"
    // The trap handler wrote the landing pad in %rax.
    // Restore rbp as it was used as frame pointer.
    "  pop %rbp                                     \n"
    "  ret                                          \n");
