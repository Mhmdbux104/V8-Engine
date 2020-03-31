// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

.type PushAllRegistersAndIterateStack, %function
.global PushAllRegistersAndIterateStack
.hidden PushAllRegistersAndIterateStack

.align 4
.code 32

PushAllRegistersAndIterateStack:
    // Calling convention source:
    //     https://en.wikipedia.org/wiki/Calling_convention#ARM_(A32)
    //
    // Push all callee-saved registers and save return address.
    push {r4-r11, lr}
    // Pass 1st parameter (r0) unchanged (Stack*).
    // Pass 2nd parameter (r1) unchanged (StackVisitor*).
    // Save 3rd parameter (r2; IterateStackCallback).
    mov r4, r2
    // Pass 3rd parameter as sp (stack pointer).
    mov r2, sp
    // Call the callback.
    blx r4
    // Discard all the registers.
    add sp, sp, #32
    // Pop lr into pc which returns and switches mode if needed.
    pop {pc}
