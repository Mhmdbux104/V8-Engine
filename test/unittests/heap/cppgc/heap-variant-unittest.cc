// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/heap-variant.h"

#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/member.h"

namespace cppgc::internal {

struct GCed : GarbageCollected<GCed> {
  virtual void Trace(cppgc::Visitor*) const {}
};

using MemberAndFloat = subtle::HeapVariant<Member<GCed>, float>;

#if defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(MemberAndFloat) == 8);
#else   // !defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(MemberAndFloat) == 12);
#endif  // !defined(CPPGC_POINTER_COMPRESSION)

struct PackedViaInheritance : public MemberAndFloat {
  unsigned char more_data;
};

#if defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(PackedViaInheritance) == 8);
#else   // !defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(PackedViaInheritance) == 12);
#endif  // !defined(CPPGC_POINTER_COMPRESSION)

struct PackedViaComposition {
  [[no_unique_address]] MemberAndFloat member_and_float;
  unsigned char more_data;
};

#if defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(PackedViaInheritance) == 8);
#else   // !defined(CPPGC_POINTER_COMPRESSION)
static_assert(sizeof(PackedViaInheritance) == 12);
#endif  // !defined(CPPGC_POINTER_COMPRESSION)

}  // namespace cppgc::internal
