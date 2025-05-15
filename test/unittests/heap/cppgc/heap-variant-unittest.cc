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

// The assumption is that there is some padding in `HeapVariant` that can still
// be used.
static_assert(MemberAndFloat::kPaddingBytes > 1);

constexpr auto kSizeWithPadding = sizeof(MemberAndFloat);

struct PackedViaInheritance : public MemberAndFloat {
  unsigned char more_data;
};

static_assert(sizeof(PackedViaInheritance) == kSizeWithPadding);
struct PackedViaComposition {
  [[no_unique_address]] MemberAndFloat member_and_float;
  unsigned char more_data;
};

static_assert(sizeof(PackedViaInheritance) == kSizeWithPadding);

}  // namespace cppgc::internal
