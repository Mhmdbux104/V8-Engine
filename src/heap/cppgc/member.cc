// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/member.h"

#include <type_traits>

#include "include/cppgc/garbage-collected.h"

namespace cppgc {
namespace internal {

#if defined(CPPGC_POINTER_COMPRESSION)
thread_local uintptr_t CageBaseGlobal::g_base_ =
    CageBaseGlobal::kLowerHalfWordMask;
#endif  // defined(CPPGC_POINTER_COMPRESSION)

#if !defined(DEBUG)
namespace {
template <typename T>
constexpr bool ItaniumCXXABIIsTrivialForThePurposesOfCalls =
    std::is_trivially_copy_constructible_v<T> &&
    std::is_trivially_move_constructible_v<T> &&
    std::is_trivially_destructible_v<T>;

struct GCed : GarbageCollected<GCed> {};

static_assert(ItaniumCXXABIIsTrivialForThePurposesOfCalls<Member<GCed>>);
static_assert(ItaniumCXXABIIsTrivialForThePurposesOfCalls<WeakMember<GCed>>);
}  // namespace
#endif

}  // namespace internal
}  // namespace cppgc
