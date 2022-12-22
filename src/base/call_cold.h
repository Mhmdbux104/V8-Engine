// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_CALL_COLD_H_
#define V8_BASE_CALL_COLD_H_

#include <type_traits>

#include "include/v8config.h"

namespace v8::base {

// Use {call_cold} for calls in hot paths that are unlikely to be executed. The
// compiler will not know that this executes a call, so it will not clobber any
// registers.
// If the call is being made, the called function will store and restore all
// registers, which might incur significant overhead.

// As a start, we added support for GCC and clang on x64. Other platforms will
// be added later, as needed.
#if V8_HOST_ARCH_X64 && V8_CC_GNU

// Define the parameter registers. Windows uses a different calling convention
// that other OSes.
#ifdef V8_OS_WIN_X64
#define REG_P1 "c"  // rcx
#define REG_P2 "d"  // rdx
#define REG_P3 "8"  // r8
#else
#define REG_P1 "D"  // rdi
#define REG_P2 "S"  // rsi
#define REG_P3 "d"  // rdx
#endif

template <typename P1, typename Fn,
          typename = std::enable_if_t<std::is_convertible_v<Fn, void (*)(P1)>>>
V8_INLINE void call_cold(const Fn& fn, P1 p1) {
  using FnPtr = void (*)(P1);
  asm("call v8_base_call_cold" : : "a"(FnPtr{fn}), REG_P1(p1) : "memory");
}

template <typename P1, typename P2, typename P3, typename Fn,
          typename =
              std::enable_if_t<std::is_convertible_v<Fn, void (*)(P1, P2, P3)>>>
V8_INLINE void call_cold(const Fn& fn, P1 p1, P2 p2, P3 p3) {
  using FnPtr = void (*)(P1, P2, P3);
  asm("call v8_base_call_cold"
      :
      : "a"(FnPtr{fn}), REG_P1(p1), REG_P2(p2), REG_P3(p3)
      : "memory");
}

#else
// Cold calls are only implemented on x64 so far. Other architectures just
// execute the call directly.
template <
    typename... Ps, typename Fn,
    typename = std::enable_if_t<std::is_convertible_v<Fn, void (*)(Ps...)>>>
V8_INLINE void call_cold(const Fn& fn, Ps... ps) {
  fn(ps...);
}
#endif

}  // namespace v8::base

#endif  // V8_BASE_CALL_COLD_H_
