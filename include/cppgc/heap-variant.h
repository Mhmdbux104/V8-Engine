// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HEAP_VARIANT_H_
#define INCLUDE_CPPGC_HEAP_VARIANT_H_

#include <algorithm>
#include <atomic>
#include <cstdint>

#include "cppgc/type-traits.h"

namespace cppgc::subtle {

// GC-safe restricted version of std::variant.
template <typename MemberType, typename OtherType>
class HeapVariant {
  // MemberType must be a Member. Weakness is not supported and would require
  // managing the type on clearing.
  static_assert(IsMemberTypeV<MemberType>);
  // OtherType must be a type that's not a Member. Types with Trace methods are
  // also not supported and would require managing a write barrier with possible
  // weakness.
  static_assert(!internal::IsTraceableV<OtherType>);
  static_assert(!IsAnyMemberTypeV<OtherType>);
  // Member could be compressed or uncompressed and OtherType should always fit.
  static_assert(sizeof(MemberType) >= sizeof(OtherType));

 public:
  static constexpr size_t kPaddingBytes =
      sizeof(HeapVariant) - (offsetof(HeapVariant, type_) + sizeof(uint8_t));

  HeapVariant() {}

 private:
  alignas(
      std::max(alignof(MemberType),
               alignof(OtherType))) char storage_[std::max(sizeof(MemberType),
                                                           sizeof(OtherType))];
  std::atomic<uint8_t> type_;
};

}  // namespace cppgc::subtle

#endif  // INCLUDE_CPPGC_HEAP_VARIANT_H_
