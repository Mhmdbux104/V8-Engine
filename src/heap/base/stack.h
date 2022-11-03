// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASE_STACK_H_
#define V8_HEAP_BASE_STACK_H_

#include "src/base/macros.h"
#include "src/base/platform/platform.h"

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
  bool IsOnStack(void* slot) const;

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
  void IteratePointersUnsafe(StackVisitor* visitor, uintptr_t stack_end) const;

  // Returns the start of the stack.
  const void* stack_start() const { return stack_start_; }

  // Sets, clears and gets the stack marker.
  void set_marker(const void* stack_marker);
  void clear_marker();
  const void* get_marker() const;

  // Mechanism for saving the callee-saved registers, required for conservative
  // stack scanning.
  static constexpr int NumberOfCalleeSavedRegisters();
  static constexpr int AlignmentForCalleeSavedRegisters();

  template <typename T1, typename T2>
  using Callback = void (*)(T1*, T2*, intptr_t*);

  template <typename T1, typename T2>
  static V8_NOINLINE void PushAllRegistersAndCallback(
      T1* ptr1, T2* ptr2, Callback<T1, T2> callback);

 private:
  const void* stack_start_;
  const void* stack_marker_ = nullptr;
};

// Function with architecture-specific implementation:
// Saves all callee-saved registers in the specified buffer.
extern "C" void SaveCalleeSavedRegisters(volatile intptr_t* buffer);

// Architecture-specific parameters for SaveCalleeSavedRegisters:
// - the size of the buffer
// - the alignment that is required for the buffer
// See Stack::PushAllRegistersAndCallback for an example of how to use it.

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
#elif V8_HOST_ARCH_PPC || V8_HOST_ARCH_PPC64
// Must be consistent with heap/base/asm/ppc/.
#error Not yet!
#elif V8_HOST_ARCH_MIPS64
// Must be consistent with heap/base/asm/mips64el/.
#error Not yet!
#elif V8_HOST_ARCH_LOONG64
// Must be consistent with heap/base/asm/loong64/.
constexpr int Stack::NumberOfCalleeSavedRegisters() { return 11; }
constexpr int Stack::AlignmentForCalleeSavedRegisters() { return 8; }
#elif V8_HOST_ARCH_S390
// Must be consistent with heap/base/asm/s390/.
#error Not yet!
#elif V8_HOST_ARCH_RISCV32 || V8_HOST_ARCH_RISCV64
// Must be consistent with heap/base/asm/riscv/.
#error Not yet!
#else
#error Unknown architecture.
#endif

template <typename T1, typename T2>
V8_NOINLINE void Stack::PushAllRegistersAndCallback(T1* ptr1, T2* ptr2,
                                                    Callback<T1, T2> callback) {
  constexpr int size_of_registers = NumberOfCalleeSavedRegisters();
  constexpr int alignment_for_registers = AlignmentForCalleeSavedRegisters();
  alignas(alignment_for_registers) volatile intptr_t buffer[size_of_registers];
  SaveCalleeSavedRegisters(buffer);
  void* current_stack_pointer = v8::base::Stack::GetCurrentStackPosition();
  callback(ptr1, ptr2, reinterpret_cast<intptr_t*>(current_stack_pointer));
}

}  // namespace heap::base

#endif  // V8_HEAP_BASE_STACK_H_
