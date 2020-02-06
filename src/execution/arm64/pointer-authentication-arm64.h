// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_ARM64_POINTER_AUTHENTICATION_ARM64_H_
#define V8_EXECUTION_ARM64_POINTER_AUTHENTICATION_ARM64_H_

#include "src/common/globals.h"
#include "src/execution/arm64/simulator-arm64.h"

namespace v8 {
namespace internal {

using v8::internal::Isolate;
#ifdef USE_SIMULATOR
using v8::internal::Simulator;
#endif

// The following functions execute on the host and therefore need a different
// path based on whether we are simulating arm64 or not.

// clang-format fails to detect this file as C++, turn it off.
// clang-format off

class PointerAuthentication : public AllStatic {
 public:
  // Authenticate the address stored in {pc_address}. {offset_from_sp} is the
  // offset between {pc_address} and the pointer used as a context for signing.
  V8_INLINE static Address AuthenticatePC(Address* pc_address,
                                          unsigned offset_from_sp) {
    uint64_t sp = reinterpret_cast<uint64_t>(pc_address) + offset_from_sp;
    uint64_t pc = reinterpret_cast<uint64_t>(*pc_address);
#ifdef USE_SIMULATOR
    pc = Simulator::AuthPAC(pc, sp, Simulator::kPACKeyIA,
                            Simulator::kInstructionPointer);
#else
    asm volatile(
        "  mov x17, %[pc]\n"
        "  mov x16, %[stack_ptr]\n"
        "  hint #12\n"  // autia1716
        "  ldr xzr, [x17]\n"
        "  mov %[pc], x17\n"
        : [pc] "+r"(pc)
        : [stack_ptr] "r"(sp)
        : "x16", "x17");
#endif
    return pc;
  }

  // Strip {pc} of its pointer authentication code.
  V8_INLINE static Address StripPAC(Address pc) {
#ifdef USE_SIMULATOR
    return Simulator::StripPAC(pc, Simulator::kInstructionPointer);
#else
    asm volatile(
        "  mov x16, lr\n"
        "  mov lr, %[pc]\n"
        "  hint #7\n"  // xpaclri
        "  mov %[pc], lr\n"
        "  mov lr, x16\n"
        : [pc] "+r"(pc)
        :
        : "x16", "lr");
    return pc;
#endif
  }

  // Sign {pc} using {sp}.
  V8_INLINE static Address SignPCWithSP(Address pc, Address sp) {
#ifdef USE_SIMULATOR
    return Simulator::AddPAC(pc, sp, Simulator::kPACKeyIA,
                             Simulator::kInstructionPointer);
#else
    asm volatile(
        "  mov x17, %[pc]\n"
        "  mov x16, %[sp]\n"
        "  hint #8\n"  // pacia1716
        "  mov %[pc], x17\n"
        : [pc] "+r"(pc)
        : [sp] "r"(sp)
        : "x16", "x17");
    return pc;
#endif
  }

  // Authenticate the address stored in {pc_address} and replace it with
  // {new_pc}, after signing it. {offset_from_sp} is the offset between
  // {pc_address} and the pointer used as a context for signing.
  V8_INLINE static void ReplacePC(Address* pc_address, Address new_pc,
                                  int offset_from_sp) {
    uint64_t sp = reinterpret_cast<uint64_t>(pc_address) + offset_from_sp;
    uint64_t old_pc = reinterpret_cast<uint64_t>(*pc_address);
#ifdef USE_SIMULATOR
    CHECK_EQ(Simulator::AuthPAC(old_pc, sp, Simulator::kPACKeyIA,
                                Simulator::kInstructionPointer),
             Simulator::StripPAC(old_pc, Simulator::kInstructionPointer));
    new_pc = Simulator::AddPAC(new_pc, sp, Simulator::kPACKeyIA,
                               Simulator::kInstructionPointer);
#else
    // Only store newly signed address after we have verified that the old
    // address is authenticated.
    asm volatile(
        "  mov x17, %[new_pc]\n"
        "  mov x16, %[sp]\n"
        "  hint #8\n"  // pacia1716
        "  mov %[new_pc], x17\n"
        "  mov x17, %[old_pc]\n"
        "  hint #12\n"  // autia1716
        "  ldr xzr, [x17]\n"
        : [new_pc] "+&r"(new_pc)
        : [sp] "r"(sp), [old_pc] "r"(old_pc)
        : "x16", "x17");
#endif
    *pc_address = new_pc;
  }

  // Authenticate the address stored in {pc_address} based on {old_context} and
  // replace it with the same address signed with {new_context} instead.
  V8_INLINE static void ReplaceContext(Address* pc_address, Address old_context,
                                       Address new_context) {
    uint64_t old_signed_pc = static_cast<uint64_t>(*pc_address);
    uint64_t new_pc;
#ifdef USE_SIMULATOR
    uint64_t raw_pc =
        Simulator::AuthPAC(old_signed_pc, old_context, Simulator::kPACKeyIA,
                           Simulator::kInstructionPointer);
    CHECK_EQ(raw_pc,
             Simulator::StripPAC(raw_pc, Simulator::kInstructionPointer));
    new_pc = Simulator::AddPAC(raw_pc, new_context, Simulator::kPACKeyIA,
                               Simulator::kInstructionPointer);
#else
    // Only store newly signed address after we have verified that the old
    // address is authenticated.
    asm volatile(
        "  mov x17, %[old_pc]\n"
        "  mov x16, %[old_ctx]\n"
        "  hint #12\n"  // autia1716
        "  mov x16, %[new_ctx]\n"
        "  hint #8\n"  // pacia1716
        "  mov %[new_pc], x17\n"
        "  mov x17, %[old_pc]\n"
        "  mov x16, %[old_ctx]\n"
        "  hint #12\n"  // autia1716
        "  ldr xzr, [x17]\n"
        : [new_pc] "=&r"(new_pc)
        : [old_pc] "r"(old_signed_pc), [old_ctx] "r"(old_context),
          [new_ctx] "r"(new_context)
        : "x16", "x17");
#endif
    *pc_address = new_pc;
  }
};

// clang-format on

}  // namespace internal
}  // namespace v8
#endif  // V8_EXECUTION_ARM64_POINTER_AUTHENTICATION_ARM64_H_
