// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_TAGGED_MEMBER_H_
#define INCLUDE_CPPGC_TAGGED_MEMBER_H_

#include <cppgc/internal/api-constants.h>
#include <cppgc/internal/logging.h>
#include <cppgc/internal/pointer-policies.h>
#include <cppgc/member.h>

#include <type_traits>

namespace cppgc {
class Visitor;
}

namespace cppgc::subtle {

// Wrapper around UncompressedMember that allows to store a random tag in Member
// alignment bits. Note that storing sentinel pointers is not allowed.
template <typename T>
class TaggedMember final {
  static constexpr size_t kTagMask =
      internal::api_constants::kDefaultAlignment - 1;
  static constexpr size_t kPointerMask = ~kTagMask;

 public:
  using Tag = size_t;
  struct PointerAngTag {
    T* pointer;
    Tag tag;
  };

  TaggedMember(T* ptr, Tag tag) {
    new (&member_) MemberType(ConstructTaggedPointer(ptr, tag));
  }

  // The API only supports setting pointer along with the tag.
  V8_INLINE void SetPointerWithTag(T* ptr, Tag tag) {
    Member() = ConstructTaggedPointer(ptr, tag);
  }

  V8_INLINE PointerAngTag GetPointerWithTag() const {
    const auto raw = reinterpret_cast<uintptr_t>(Member().Get());
    return {reinterpret_cast<T*>(raw & kPointerMask),
            static_cast<Tag>(raw & kTagMask)};
  }

 private:
  friend class cppgc::Visitor;

#if defined(DEBUG)
  using CheckingPolicy = internal::SameThreadTaggedEnabledCheckingPolicy;
#else
  using CheckingPolicy = internal::DisabledCheckingPolicy;
#endif

  // The class relies on the write-barrier being indifferent to tag presence.
  using MemberType =
      cppgc::internal::BasicMember<T, internal::StrongMemberTag,
                                   internal::DijkstraWriteBarrierPolicy,
                                   CheckingPolicy, internal::RawPointer>;

  V8_INLINE static T* ConstructTaggedPointer(T* ptr, Tag tag) {
    CPPGC_DCHECK(ptr != kSentinelPointer);
    CPPGC_DCHECK((reinterpret_cast<uintptr_t>(ptr) & kTagMask) == 0);
    CPPGC_DCHECK((tag & kTagMask) == 0);
    return reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(ptr) | tag);
  }

  V8_INLINE T* GetPointerAtomic() const {
    const auto raw = reinterpret_cast<uintptr_t>(Member().GetRawAtomic());
    return reinterpret_cast<T*>(raw & kPointerMask);
  }

  V8_INLINE const MemberType& Member() const {
    return reinterpret_cast<const MemberType&>(member_);
  }

  V8_INLINE MemberType& Member() {
    return reinterpret_cast<MemberType&>(member_);
  }

  std::aligned_storage_t<sizeof(MemberType), alignof(MemberType)> member_;
};

}  // namespace cppgc::subtle

#endif  // INCLUDE_CPPGC_TAGGED_MEMBER_H_
