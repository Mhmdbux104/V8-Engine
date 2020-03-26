// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/stack.h"

#include <limits>

#include "src/heap/cppgc/globals.h"

namespace cppgc {
namespace internal {

namespace {

uintptr_t GetCurrentStackPosition() {
#if V8_CC_MSVC
  return reinterpret_cast<uintptr_t>(_AddressOfReturnAddress());
#else
  return reinterpret_cast<uintptr_t>(__builtin_frame_address(0));
#endif
}

}  // namespace

using IterateStackCallback = void (Stack::*)(StackVisitor*, intptr_t*) const;
extern "C" void PushAllRegistersAndIterateStack(const Stack*, StackVisitor*,
                                                IterateStackCallback);

Stack::Stack(void* stack_start) : stack_start_(stack_start) {}

bool Stack::IsOnStack(void** slot) const {
  return GetCurrentStackPosition() <= reinterpret_cast<uintptr_t>(slot) &&
         reinterpret_cast<uintptr_t>(slot) <=
             reinterpret_cast<uintptr_t>(stack_start_);
}

void Stack::IteratePointers(StackVisitor* visitor) const {
  PushAllRegistersAndIterateStack(this, visitor, &Stack::IteratePointersImpl);
}

void Stack::IteratePointersImpl(StackVisitor* visitor,
                                intptr_t* stack_end) const {
  uintptr_t* current = reinterpret_cast<uintptr_t*>(
      reinterpret_cast<uintptr_t>(stack_end) & ~kAddressMask);
  for (; current < stack_start_; ++current) {
    uintptr_t address = *current;
    // TODO(mlippautz): MSAN unpoison |address| which allows working with
    // uninitialized and poisoned stacks.
    visitor->VisitPointer(reinterpret_cast<void*>(address));
  }
}

}  // namespace internal
}  // namespace cppgc
