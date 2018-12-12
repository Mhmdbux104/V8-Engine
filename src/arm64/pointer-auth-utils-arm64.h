// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ARM64_POINTER_AUTH_UTILS_ARM64_H_
#define V8_ARM64_POINTER_AUTH_UTILS_ARM64_H_

#include "src/arm64/simulator-arm64.h"

namespace v8 {
namespace internal {

using v8::internal::Isolate;
using v8::internal::Simulator;

// clang-format off
// Sign the given program counter using the given stack pointer.
// This executes on the host and therefore needs a different path
// based on whether we are simulating arm64 or not.
inline uint64_t SignPCWithSP(uint64_t pc, uint64_t sp) {
#ifdef USE_SIMULATOR
  pc = Simulator::AddPAC(pc, sp, Simulator::kPACKeyIA,
                         Simulator::kInstructionPointer);
#else
  asm volatile("mov x17, %[ret_in]\n\t"
               "mov x16, %[stack_ptr]\n\t"
               "hint 0x8\n\t"  // PACIA1716
               "mov %[ret], x17\n\t"
               : [ret] "=r" (pc)
               : [ret_in] "r" (pc), [stack_ptr] "r" (sp)
               : "x16", "x17");
#endif
  return pc;
}

inline uint64_t AuthenticatePCwithSP(uint64_t pc, uint64_t sp) {
#ifdef USE_SIMULATOR
  pc = Simulator::AuthPAC(pc, sp, Simulator::kPACKeyIA,
                          Simulator::kInstructionPointer);
#else
  asm volatile("mov x17, %[ret_in]\n\t"
               "mov x16, %[stack_ptr]\n\t"
               "hint 0xc\n\t"  // AUTIA1716
               "mov %[ret], x17\n\t"
               : [ret] "=r" (pc)
               : [ret_in] "r" (pc), [stack_ptr] "r" (sp)
               : "x16", "x17");
#endif
  return pc;
}
// clang-format on

}  // namespace internal
}  // namespace v8

#endif  // V8_ARM64_POINTER_AUTH_UTILS_ARM64_H_
