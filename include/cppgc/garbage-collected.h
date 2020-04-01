// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_GARBAGE_COLLECTED_H_
#define INCLUDE_CPPGC_GARBAGE_COLLECTED_H_

#include <type_traits>

#include "include/cppgc/internals.h"
#include "include/cppgc/platform.h"

namespace cppgc {
namespace internal {

class HeapObjectHeader;

template <typename T, typename = void>
struct IsGarbageCollectedMixinType : std::false_type {
  static_assert(sizeof(T), "T must be fully defined");
};

template <typename T>
struct IsGarbageCollectedMixinType<
    T,
    void_t<typename std::remove_const_t<T>::IsGarbageCollectedMixinTypeMarker>>
    : std::true_type {
  static_assert(sizeof(T), "T must be fully defined");
};

template <typename T, typename = void>
struct IsGarbageCollectedType : IsGarbageCollectedMixinType<T> {
  static_assert(sizeof(T), "T must be fully defined");
};

template <typename T>
struct IsGarbageCollectedType<
    T, void_t<typename std::remove_const_t<T>::IsGarbageCollectedTypeMarker>>
    : std::true_type {
  static_assert(sizeof(T), "T must be fully defined");
};

class __thisIsHereToForceASemicolonAfterThisMacro {};

class GarbageCollectedBase {
 public:
  // Must use MakeGarbageCollected.
  void* operator new(size_t) = delete;
  void* operator new[](size_t) = delete;
  // The garbage collector is taking care of reclaiming the object. Also,
  // virtual destructor requires an unambiguous, accessible 'operator delete'.
  void operator delete(void*) {
#ifdef V8_ENABLE_CHECKS
    internal::Abort();
#endif  // V8_ENABLE_CHECKS
  }
  void operator delete[](void*) = delete;

 protected:
  GarbageCollectedBase() = default;
};

}  // namespace internal

template <typename>
class GarbageCollected : public internal::GarbageCollectedBase {
 public:
  using IsGarbageCollectedTypeMarker = void;

 protected:
  GarbageCollected() = default;
};

class GarbageCollectedMixin : public internal::GarbageCollectedBase {
 public:
  using IsGarbageCollectedMixinTypeMarker = void;

  // Sentinel used to mark not-fully-constructed mixins.
  static constexpr void* kNotFullyConstructedObject = nullptr;

  // TODO(chromium:1056170): Add virtual Trace method.

 protected:
  // Provide default implementation that indicate that the vtable is not yet
  // set up properly. This is used to to get gcinfos for mixins so that
  // these objects can be processed later on.
  virtual const void* GetObjectStart() const {
    return kNotFullyConstructedObject;
  }

  template <typename T>
  static void CheckUsingType() {
    static_assert(
        internal::IsSubclassOfTemplate<T, GarbageCollected>::value,
        "only garbage collected objects can have garbage collected mixins");
  }

  GarbageCollectedMixin() = default;

 private:
  friend class internal::HeapObjectHeader;
};

// The USING_GARBAGE_COLLECTED_MIXIN macro defines all methods and markers
// needed for handling mixins. HasUsingGarbageCollectedMixinMacro is used
// by theclang GC plugin to check for proper usages of the
// USING_GARBAGE_COLLECTED_MIXIN macro.
#define USING_GARBAGE_COLLECTED_MIXIN(TYPE)        \
 public:                                           \
  typedef int HasUsingGarbageCollectedMixinMacro;  \
  const void* GetObjectStart() const override {    \
    GarbageCollectedMixin::CheckUsingType<         \
        typename std::remove_const<TYPE>::type>(); \
    return static_cast<const TYPE*>(this);         \
  }                                                \
                                                   \
 private:                                          \
  friend class internal::__thisIsHereToForceASemicolonAfterThisMacro

// Merge two or more Mixins into one:
//
//  class A : public GarbageCollectedMixin {};
//  class B : public GarbageCollectedMixin {};
//  class C : public A, public B {
//    // C::GetTraceDescriptor is now ambiguous because there are two
//    // candidates: A::GetTraceDescriptor and B::GetTraceDescriptor.  Ditto for
//    // other functions.
//
//    MERGE_GARBAGE_COLLECTED_MIXINS();
//    // The macro defines C::GetTraceDescriptor, similar to
//    GarbageCollectedMixin,
//    // so that they are no longer ambiguous.
//    // USING_GARBAGE_COLLECTED_MIXIN(TYPE) overrides them later and provides
//    // the implementations.
//  };
#define MERGE_GARBAGE_COLLECTED_MIXINS()        \
 public:                                        \
  const void* GetObjectStart() const override { \
    return kNotFullyConstructedObject;          \
  }                                             \
                                                \
 private:                                       \
  friend class internal::__thisIsHereToForceASemicolonAfterThisMacro

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_GARBAGE_COLLECTED_H_
