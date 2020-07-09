// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_DEOPTIMIZER_ARM64_DEOPTIMIZER_POINTER_AUTH_H_
#define V8_DEOPTIMIZER_ARM64_DEOPTIMIZER_POINTER_AUTH_H_

#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/execution/arm64/simulator-arm64.h"
#include "src/execution/pointer-authentication.h"

namespace v8 {
namespace internal {

// clang-format fails to detect this file as C++, turn it off.
// clang-format off

// Sign {pc} using {sp}.
V8_INLINE Address Deoptimizer::SignAndCheckPC(Address pc, Address sp) {
#ifdef USE_SIMULATOR
  CHECK(IsValidReturnAddress(PointerAuthentication::StripPAC(pc)));
  return Simulator::AddPAC(pc, sp, Simulator::kPACKeyIB,
      Simulator::kInstructionPointer);
#else
  asm volatile(
      "  mov x17, %[pc]\n"
      "  mov x16, %[sp]\n"
      "  pacib1716\n"
      "  mov %[pc], x17\n"
      : [pc] "+r"(pc)
      : [sp] "r"(sp)
      : "x16", "x17");
  CHECK(IsValidReturnAddress(PointerAuthentication::StripPAC(pc)));
  return pc;
#endif
}

// clang-format on

}  // namespace internal
}  // namespace v8

#endif  // V8_DEOPTIMIZER_ARM64_DEOPTIMIZER_POINTER_AUTH_H_
