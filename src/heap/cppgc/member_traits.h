// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MEMBER_TRAITS_H_
#define V8_HEAP_CPPGC_MEMBER_TRAITS_H_

#include <type_traits>

#include "include/cppgc/member.h"

namespace cppgc {

namespace internal {

template <typename T>
struct IsWeak : std::false_type {};

template <typename T, typename WriteBarrierPolicy>
struct IsWeak<BasicWeakMember<T, WriteBarrierPolicy>> : std::true_type {};

}  // namespace internal

}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MEMBER_TRAITS_H_
