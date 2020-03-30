// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_MEMBER_H_
#define INCLUDE_CPPGC_MEMBER_H_

#include <atomic>
#include <cstddef>

#include "include/cppgc/garbage-collected.h"
#include "include/v8config.h"

namespace cppgc {

namespace internal {

class V8_EXPORT MemberPointerVerifier {
 public:
  MemberPointerVerifier() {
#if V8_ENABLE_CHECKS
    (void)impl_;
    Init();
#endif
  }
  void CheckPointer(void* ptr) {
#if V8_ENABLE_CHECKS
    CheckPointerImpl(ptr);
#endif
  }

 private:
  void Init();
  void CheckPointerImpl(void* ptr);

#if V8_ENABLE_CHECKS
  void* impl_;
#endif
};

struct DijkstraBarrierPolicy {
  static void WriteBarrier(const void*, const void*) {
    // TODO(bikineev): Add actual implementation.
  }
};

struct NullBarrierPolicy {
  static void WriteBarrier(const void*, const void*) {}
};

// The basic class from which all Member classes are 'generated'.
template <typename T, class WeaknessTag, class WriteBarrierPolicy>
class BasicMember : private MemberPointerVerifier {
  // TODO(bikineev): Add assert for Mixins.
  static_assert(IsGarbageCollectedType<T>::value,
                "Members must point to GarbageCollected classes.");

 public:
  BasicMember() = default;
  BasicMember(std::nullptr_t) {}  // NOLINT
  // Constructors don't issue write barriers due to initializing stores.
  BasicMember(T* raw) : raw_(raw) { CheckPointer(raw_); }  // NOLINT
  // TODO(bikineev): This overload is used ubiquitously in Blink. Reeavalute the
  // possibility to remove it.
  BasicMember(T& raw) : BasicMember(&raw) {}  // NOLINT
  BasicMember(const BasicMember& other) : raw_(other.raw_) {
    CheckPointer(raw_);
  }
  // Allow heterogeneous construction.
  template <typename U, typename OtherBarrierPolicy, typename OtherWeaknessTag>
  BasicMember(const BasicMember<U, OtherWeaknessTag, OtherBarrierPolicy>& other)
      : raw_(other) {
    CheckPointer(raw_);
  }

  BasicMember& operator=(const BasicMember& other) {
    return operator=(other.Get());
  }
  // Allow heterogeneous assignment.
  template <typename U, typename OtherWeaknessTag, typename OtherBarrierPolicy>
  BasicMember& operator=(
      const BasicMember<U, OtherWeaknessTag, OtherBarrierPolicy>& other) {
    return operator=(other.Get());
  }
  BasicMember& operator=(T* other) {
    SetRawAtomic(other);
    WriteBarrier();
    CheckPointer(Get());
    return *this;
  }
  BasicMember& operator=(std::nullptr_t) {
    Clear();
    return *this;
  }

  template <typename U, typename OtherWeaknessTag, typename OtherBarrierPolicy>
  void Swap(BasicMember<U, OtherWeaknessTag, OtherBarrierPolicy>& other) {
    T* tmp = Get();
    *this = other;
    other = tmp;
  }

  explicit operator bool() const { return Get(); }
  operator T*() const { return Get(); }
  T* operator->() const { return Get(); }
  T& operator*() const { return *Get(); }

  T* Get() const { return GetRawAtomic(); }

  void Clear() { SetRawAtomic(nullptr); }

  T* Release() {
    T* result = Get();
    Clear();
    return result;
  }

 private:
  void SetRawAtomic(T* raw) {
    reinterpret_cast<std::atomic<T*>*>(&raw_)->store(raw,
                                                     std::memory_order_relaxed);
  }
  T* GetRawAtomic() const {
    return reinterpret_cast<const std::atomic<T*>*>(&raw_)->load(
        std::memory_order_relaxed);
  }

  void WriteBarrier() const {
    WriteBarrierPolicy::WriteBarrier(reinterpret_cast<const void*>(&raw_),
                                     static_cast<const void*>(raw_));
  }

  T* raw_ = nullptr;
};

template <typename T1, typename WeaknessTag1, typename WriteBarrierPolicy1,
          typename T2, typename WeaknessTag2, typename WriteBarrierPolicy2>
bool operator==(BasicMember<T1, WeaknessTag1, WriteBarrierPolicy1> member1,
                BasicMember<T2, WeaknessTag2, WriteBarrierPolicy2> member2) {
  return member1.Get() == member2.Get();
}

template <typename T1, typename WeaknessTag1, typename WriteBarrierPolicy1,
          typename T2, typename WeaknessTag2, typename WriteBarrierPolicy2>
bool operator!=(BasicMember<T1, WeaknessTag1, WriteBarrierPolicy1> member1,
                BasicMember<T2, WeaknessTag2, WriteBarrierPolicy2> member2) {
  return !(member1 == member2);
}

template <typename T, typename WriteBarrierPolicy>
using BasicStrongMember =
    BasicMember<T, class StongMemberTag, WriteBarrierPolicy>;

template <typename T, typename WriteBarrierPolicy>
using BasicWeakMember = BasicMember<T, class WeakMemberTag, WriteBarrierPolicy>;

}  // namespace internal

// Members are used in classes to contain strong pointers to other oilpan heap
// allocated objects.
// All Member fields of a class must be traced in the class' trace method.
// During the mark phase of the GC all live objects are marked as live and
// all Member fields of a live object will be traced marked as live as well.
template <typename T>
using Member = internal::BasicStrongMember<T, internal::DijkstraBarrierPolicy>;

// WeakMember is similar to Member in that it is used to point to other oilpan
// heap allocated objects.
// However instead of creating a strong pointer to the object, the WeakMember
// creates a weak pointer, which does not keep the pointee alive. Hence if all
// pointers to to a heap allocated object are weak the object will be garbage
// collected. At the time of GC the weak pointers will automatically be set to
// null.
template <typename T>
using WeakMember =
    internal::BasicWeakMember<T, internal::DijkstraBarrierPolicy>;

// UntracedMember is a pointer to an on-heap object that is not traced for some
// reason. Please don't use this unless you understand what you're doing.
// Basically, all pointers to on-heap objects must be stored in either of
// Persistent, Member or WeakMember. It is not allowed to leave raw pointers to
// on-heap objects. However, there can be scenarios where you have to use raw
// pointers for some reason, and in that case you can use UntracedMember. Of
// course, it must be guaranteed that the pointing on-heap object is kept alive
// while the raw pointer is pointing to the object.
template <typename T>
using UntracedMember = internal::BasicMember<T, class UntracedMemberTag,
                                             internal::NullBarrierPolicy>;

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_MEMBER_H_
