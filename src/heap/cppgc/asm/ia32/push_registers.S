// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

.att_syntax

.text

.type PushAllRegistersAndIterateStack, %function
.global PushAllRegistersAndIterateStack
.hidden PushAllRegistersAndIterateStack
PushAllRegistersAndIterateStack:
    // Push all callee-saved registers to get them on the stack for conservative
    // stack scanning.
    //
    // We maintain 16-byte alignment at calls. There is an 4-byte return address
    // on the stack and we push 28 bytes which maintains 16-byte stack alignment
    // at the call.
    //
    // The following assumes cdecl calling convention.
    // Source: https://en.wikipedia.org/wiki/X86_calling_conventions#cdecl
    //
    // [ IterateStackCallback ]
    // [ StackVisitor*        ]
    // [ Stack*               ]
    // [ ret                  ]
    push %ebp
    movl %esp, %ebp
    push %ebx
    push %esi
    push %edi
    // Save 3rd parameter (IterateStackCallback).
    movl 28(%esp), %ecx
    // Pass 3rd parameter as esp (stack pointer).
    push %esp
    // Pass 2nd parameter (StackVisitor*).
    push 28(%esp)
    // Pass 1st parameter (Stack*).
    push 28(%esp)
    call *%ecx
    // Pop the callee-saved registers.
    addl $24, %esp
    // Restore rbp as it was used as frame pointer.
    pop %ebp
    ret
