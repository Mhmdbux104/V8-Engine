// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HAVE_TARGET_OS
#error "File assumes V8_TARGET_OS_* defines are present"
#endif  // V8_HAVE_TARGET_OS

// Push all callee-saved registers to get them on the stack for conservative
// stack scanning.
//
// Do not add any C code to the function. The function is naked to avoid
// emitting a prologue/epilogue that could violate alginment computations.
extern "C" __attribute__((naked, noinline)) void
PushAllRegistersAndIterateStack(void* /* {Stack*} */,
                                void* /* {StackVisitor*} */,
                                void* /* {IterateStackCallback} */) {
#ifdef V8_TARGET_OS_WIN

#error "Not yet supported"

#else  // !V8_TARGET_OS_WIN

  // We maintain 16-byte alignment at calls. There is an 4-byte return address
  // on the stack and we push 28 bytes which maintains 16-byte stack alignment
  // at the call.
  //
  // The following assumes cdecl calling convention.
  // Source: https://en.wikipedia.org/wiki/X86_calling_conventions#cdecl
  //
  //  [ IterateStackCallback ]
  //  [ StackVisitor*        ]
  //  [ Stack*               ]
  //  [ ret                  ]
  asm volatile(
      // ebp is callee-saved. Maintain proper frame pointer for debugging.
      " push %ebp           \n"
      " movl %esp, %ebp     \n"
      " push %ebx           \n"
      " push %esi           \n"
      " push %edi           \n"
      // Save 3rd parameter (IterateStackCallback).
      " movl 28(%esp), %ecx \n"
      // Pass 3rd parameter as esp (stack pointer).
      " push %esp           \n"
      // Pass 2nd parameter (StackVisitor*).
      " push 28(%esp)       \n"
      // Pass 1st parameter (Stack*).
      " push 28(%esp)       \n"
      " call *%ecx          \n"
      // Pop the callee-saved registers.
      " addl $24, %esp      \n"
      // Restore rbp as it was used as frame pointer.
      " pop %ebp            \n"
      " ret                 \n");

#endif  // !V8_TARGET_OS_WIN
}
