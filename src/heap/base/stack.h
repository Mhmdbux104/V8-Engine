// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASE_STACK_H_
#define V8_HEAP_BASE_STACK_H_

#include "src/base/macros.h"
#include "src/base/platform/platform.h"

// We use getcontext for storing the values of registers if we're on POSIX,
// except if we're on Android, Darwin or Fuschia.
//
// Notice that getcontext is marked as obsolescent in POSIX.1-2008 but it is
// still supported on most POSIX systems. Setting V8_USE_GETCONTEXT to zero
// falls back to architecture-specific implementations (written in assembly) of
// SaveCalleeSavedRegisters. This should always work correctly.
// https://pubs.opengroup.org/onlinepubs/009695399/functions/getcontext.html

#if V8_OS_ANDROID || V8_OS_DARWIN || V8_OS_FUCHSIA || !V8_OS_POSIX
#define V8_USE_GETCONTEXT 0
#else
#define V8_USE_GETCONTEXT 1
#endif

#if V8_USE_GETCONTEXT
#include <ucontext.h>
#endif  // V8_USE_GETCONTEXT

namespace heap::base {

class StackVisitor {
 public:
  virtual ~StackVisitor() = default;
  virtual void VisitPointer(const void* address) = 0;
};

// Abstraction over the stack. Supports handling of:
// - native stack;
// - ASAN/MSAN;
// - SafeStack: https://releases.llvm.org/10.0.0/tools/clang/docs/SafeStack.html
class V8_EXPORT_PRIVATE Stack final {
 public:
  explicit Stack(const void* stack_start = nullptr);

  // Sets the start of the stack.
  void SetStackStart(const void* stack_start);

  // Returns true if |slot| is part of the stack and false otherwise.
  bool IsOnStack(const void* slot) const;

  // Word-aligned iteration of the stack. Callee-saved registers are pushed to
  // the stack before iterating pointers. Slot values are passed on to
  // `visitor`.
  void IteratePointers(StackVisitor* visitor) const;

  // Word-aligned iteration of the stack, starting at `stack_end`. Slot values
  // are passed on to `visitor`. This is intended to be used with verifiers that
  // only visit a subset of the stack of IteratePointers().
  //
  // **Ignores:**
  // - Callee-saved registers.
  // - SafeStack.
  void IteratePointersUnsafe(StackVisitor* visitor,
                             const void* stack_end) const;

  // Returns the start of the stack.
  const void* stack_start() const { return stack_start_; }

  // Sets, clears and gets the stack marker.
  void set_marker(const void* stack_marker);
  void clear_marker();
  const void* get_marker() const;

  // Mechanism for saving the callee-saved registers, required for conservative
  // stack scanning.

  struct CalleeSavedRegisters;
  static void StoreCalleeSavedRegisters(
      volatile CalleeSavedRegisters* registers);

  static constexpr int NumberOfCalleeSavedRegisters();
  static constexpr int AlignmentForCalleeSavedRegisters();

  using Callback = void (*)(StackVisitor*, const void*, const void*);

  static V8_NOINLINE void PushAllRegistersAndCallback(StackVisitor* visitor,
                                                      const void* stack_start,
                                                      Callback callback);

 private:
  const void* stack_start_;
  const void* stack_marker_ = nullptr;
};

// Architecture-specific parameters for Stack::CalleeSavedRegisters:
// - the size of the buffer
// - the alignment that is required for the buffer

#if V8_HOST_ARCH_IA32
// Must be consistent with heap/base/asm/ia32/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 3; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 4; }
#elif V8_HOST_ARCH_X64
// Must be consistent with heap/base/asm/x64/.
#ifdef _WIN64
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 28; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 16; }
#else   // !_WIN64
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 5; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#endif  // !_WIN64
#elif V8_HOST_ARCH_ARM64
// Must be consistent with heap/base/asm/arm64/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 11; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_ARM
// Must be consistent with heap/base/asm/arm/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 8; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 4; }
#elif V8_HOST_ARCH_PPC64
// Must be consistent with heap/base/asm/ppc/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 20; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_PPC
// Must be consistent with heap/base/asm/ppc/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 20; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 4; }
#elif V8_HOST_ARCH_MIPS64
// Must be consistent with heap/base/asm/mips64el/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 9; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_LOONG64
// Must be consistent with heap/base/asm/loong64/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 11; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_S390
// Must be consistent with heap/base/asm/s390/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 10; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_RISCV32
// Must be consistent with heap/base/asm/riscv/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 12; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 4; }
#elif V8_HOST_ARCH_RISCV64
// Must be consistent with heap/base/asm/riscv/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 12; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#else
#error Unknown architecture.
#endif

#if V8_USE_GETCONTEXT
struct Stack::CalleeSavedRegisters {
  ucontext_t ctx;
};
#else
struct Stack::CalleeSavedRegisters {
  alignas(AlignmentForCalleeSavedRegisters())
      intptr_t buffer[NumberOfCalleeSavedRegisters()];
};
#endif  // V8_USE_GETCONTEXT

}  // namespace heap::base

#endif  // V8_HEAP_BASE_STACK_H_
