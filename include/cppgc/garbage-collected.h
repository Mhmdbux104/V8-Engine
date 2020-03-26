// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_GARBAGE_COLLECTED_H_
#define INCLUDE_CPPGC_GARBAGE_COLLECTED_H_

#include <type_traits>

#include "include/v8config.h"

namespace cppgc {
namespace internal {

template <typename T>
class V8_EXPORT IsGarbageCollectedMixinType final {
  using NonConstType = typename std::remove_const<T>::type;

  template <typename U>
  static std::true_type CheckGarbageCollectedMixinType(
      typename U::IsGarbageCollectedMixinMarker*);
  template <typename U>
  static std::false_type CheckGarbageCollectedMixinType(...);

  using IsGarbageCollectedMixin =
      decltype(CheckGarbageCollectedMixinType<NonConstType>(nullptr));
  static constexpr IsGarbageCollectedMixin is_garbage_collected_mixin{};

 public:
  static_assert(sizeof(T), "T must be fully defined");

  static constexpr bool value = is_garbage_collected_mixin;
};

template <typename T>
constexpr bool IsGarbageCollectedMixinType<T>::value;

template <typename T>
class V8_EXPORT IsGarbageCollectedType {
  using NonConstType = typename std::remove_const<T>::type;

  template <typename U>
  static std::true_type CheckGarbageCollectedType(
      typename U::IsGarbageCollectedTypeMarker*);
  template <typename U>
  static std::false_type CheckGarbageCollectedType(...);

  using IsGarbageCollected =
      decltype(CheckGarbageCollectedType<NonConstType>(nullptr));
  static constexpr IsGarbageCollected is_garbage_collected{};

 public:
  static_assert(sizeof(T), "T must be fully defined");

  // Separately check for GarbageCollectedMixin, which declares a different
  // marker typedef, to avoid resolution ambiguity for cases like
  // IsGarbageCollectedType<B> over:
  //
  //    class A : public GarbageCollected<A>, public GarbageCollectedMixin {
  //        USING_GARBAGE_COLLECTED_MIXIN(A);
  //        ...
  //    };
  //    class B : public A, public GarbageCollectedMixin { ... };
  static constexpr bool value =
      is_garbage_collected || IsGarbageCollectedMixinType<T>::value;
};

template <typename T>
constexpr bool IsGarbageCollectedType<T>::value;

}  // namespace internal

template <typename>
class V8_EXPORT GarbageCollected {
 public:
  using IsGarbageCollectedTypeMarker = void;

  // Must use MakeGarbageCollected.
  void* operator new(size_t) = delete;
  void* operator new[](size_t) = delete;
  // The garbage collector is taking care of reclaiming the object. Also,
  // virtual destructor requires an unambiguous, accessible 'operator delete'.
  void operator delete(void*) {
    // TODO(mlippautz): Crash here.
  }
  void operator delete[](void*) = delete;

 protected:
  GarbageCollected() = default;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_GARBAGE_COLLECTED_H_
