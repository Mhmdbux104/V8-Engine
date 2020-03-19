// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/finalizer-trait.h"
#include <type_traits>
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

// Trivially destructible types.
class TypeWithoutDestructor {};
class TypeWithPrimitive {
 public:
  int foo = 0;
};

class InvokeCounter {
 public:
  static size_t kCallcount;
  static void Reset() { kCallcount = 0; }
  static void Invoke() { kCallcount++; }
};

size_t InvokeCounter::kCallcount = 0;

class TypeWithDestructor : public InvokeCounter {
 public:
  ~TypeWithDestructor() { Invoke(); }
};

class TypeWithCustomFinalizationMethod : public InvokeCounter {
 public:
  void FinalizeGarbageCollectedObject() { Invoke(); }
};

template <typename Type>
void ExpectFinalizerIsInvoked() {
  InvokeCounter::Reset();
  auto* twd = new Type();
  EXPECT_NE(nullptr, FinalizerTrait<Type>::kCallback);
  FinalizerTrait<Type>::kCallback(twd);
  EXPECT_EQ(1u, InvokeCounter::kCallcount);
  operator delete(twd);
}

}  // namespace

TEST(FinalizerTrait, TypeWithoutDestructorHasNoFinalizer) {
  static_assert(std::is_trivially_destructible<TypeWithoutDestructor>::value,
                "trivially destructible");
  EXPECT_EQ(nullptr, FinalizerTrait<TypeWithoutDestructor>::kCallback);
}

TEST(FinalizerTrait, TypeWithPrimitiveHasNoFinalizer) {
  static_assert(std::is_trivially_destructible<TypeWithPrimitive>::value,
                "trivially destructible");
  EXPECT_EQ(nullptr, FinalizerTrait<TypeWithPrimitive>::kCallback);
}

TEST(FinalizerTrait, FinalizerMatchesDestructorForTypeWithDestructor) {
  ExpectFinalizerIsInvoked<TypeWithDestructor>();
}

TEST(FinalizerTrait, FinalizerMatchesTypeWithCustomFinalizationMethod) {
  ExpectFinalizerIsInvoked<TypeWithCustomFinalizationMethod>();
}

}  // namespace internal
}  // namespace cppgc
