// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_ARM64_POINTER_AUTH_UTILS_ARM64_H_
#define V8_EXECUTION_ARM64_POINTER_AUTH_UTILS_ARM64_H_

#include "src/execution/arm64/simulator-arm64.h"

namespace v8 {
namespace internal {

using v8::internal::Isolate;
#ifdef USE_SIMULATOR
using v8::internal::Simulator;
#endif

// The following functions execute on the host and therefore need a different
// path based on whether we are simulating arm64 or not.

// clang-format off

// Sign {pc} using {sp}. This is a macro to ensure it gets inlined.
#ifdef USE_SIMULATOR
#define SIGN_PC_WITH_SP(pc, sp)                            \
({                                                         \
  uint64_t _pc = pc;                                       \
  _pc = Simulator::AddPAC(pc, sp, Simulator::kPACKeyIA,    \
                          Simulator::kInstructionPointer); \
  _pc;                                                     \
})
#else
#define SIGN_PC_WITH_SP(pc, sp)                            \
({                                                         \
  uint64_t _pc = pc;                                       \
  asm volatile("mov x17, %[pc_in]\n\t"                     \
               "mov x16, %[stack_ptr]\n\t"                 \
               "pacia1716\n\t"                             \
               "mov %[pc_out], x17\n\t"                    \
               : [pc_out] "=r" (_pc)                       \
               : [pc_in] "r" (_pc), [stack_ptr] "r" (sp)   \
               : "x16", "x17");                            \
  _pc;                                                     \
})
#endif

// Authenticate the address stored in {pc_address} and replace it with
// {new_pc}, after signing it. {offset_from_sp} is the offset between
// {pc_address} and the pointer used as a context for signing.
// This is a macro to ensure it gets inlined.
#ifdef USE_SIMULATOR
#define RELOCATE_PC(pc_address, new_pc, offset_from_sp)                   \
{                                                                         \
  uint64_t _sp = reinterpret_cast<uint64_t>(pc_address) + offset_from_sp; \
  uint64_t _old_pc = reinterpret_cast<uint64_t>(*pc_address);             \
  CHECK_EQ(Simulator::AuthPAC(_old_pc, _sp, Simulator::kPACKeyIA,         \
                              Simulator::kInstructionPointer),            \
           Simulator::StripPAC(_old_pc, Simulator::kInstructionPointer)); \
  uint64_t _new_pc = Simulator::AddPAC(new_pc, _sp, Simulator::kPACKeyIA, \
                                       Simulator::kInstructionPointer);   \
  *pc_address = _new_pc;                                                  \
}
#else
#define RELOCATE_PC(pc_address, new_pc, offset_from_sp)                   \
{                                                                         \
  uint64_t _sp = reinterpret_cast<uint64_t>(pc_address) + offset_from_sp; \
  uint64_t _old_pc = reinterpret_cast<uint64_t>(*pc_address);             \
  uint64_t _new_pc = new_pc;                                              \
  Address *_pc_address = pc_address;                                      \
  /* Only store newly signed address after we have verified that the old  \
     address is authenticated. */                                         \
  asm volatile("mov x17, %[pc_in]\n\t"                                    \
               "mov x16, %[stack_ptr]\n\t"                                \
               "pacia1716\n\t"                                            \
               "mov %[pc_out], x17\n\t"                                   \
               "mov x17, %[old_pc]\n\t"                                   \
               "autia1716\n\t"                                            \
               "ldr xzr, [x17]\n\t"                                       \
               "str %[pc_out], [%[pc_addr]]\n\t"                          \
               : [pc_out] "=r" (_new_pc)                                  \
               : [pc_in] "r" (_new_pc), [stack_ptr] "r" (_sp),            \
                 [old_pc] "r" (_old_pc), [pc_addr] "r" (_pc_address)      \
               : "x16", "x17", "memory");                                 \
}
#endif

// Authenticate {pc} with {sp}.
V8_INLINE uint64_t AuthenticatePCWithSP(uint64_t pc, uint64_t sp) {
#ifdef USE_SIMULATOR
  pc = Simulator::AuthPAC(pc, sp, Simulator::kPACKeyIA,
                          Simulator::kInstructionPointer);
#else
  asm volatile("mov x17, %[pc_in]\n\t"
               "mov x16, %[stack_ptr]\n\t"
               "autia1716\n\t"
               "ldr xzr, [x17]\n\t"
               "mov %[pc_out], x17\n\t"
               : [pc_out] "=r" (pc)
               : [pc_in] "r" (pc), [stack_ptr] "r" (sp)
               : "x16", "x17");
#endif
  return pc;
}

// Authenticate the address stored in {pc_address}. {offset_from_sp} is the
// offset between {pc_address} and the pointer used as a context for signing.
V8_INLINE uint64_t AuthenticatePC(Address* pc_address,
                                  unsigned offset_from_sp) {
  uint64_t sp = reinterpret_cast<uint64_t>(pc_address) + offset_from_sp;
  uint64_t pc = reinterpret_cast<uint64_t>(*pc_address);
  return AuthenticatePCWithSP(pc, sp);
}

// clang-format on

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_ARM64_POINTER_AUTH_UTILS_ARM64_H_
