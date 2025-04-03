// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/dynamically-sized-garbage-collected-mixin.h"

#include <type_traits>

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/macros.h"
#include "include/cppgc/persistent.h"
#include "include/cppgc/type-traits.h"
#include "src/heap/cppgc/object-allocator.h"
#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc::internal {

namespace {

class DynamicallySizedGarbageCollectedTest : public testing::TestWithHeap {};

class GCed : public GarbageCollected<GCed> {
 public:
  static size_t destructor_count;

  ~GCed() { ++destructor_count; }

  void Trace(Visitor*) const {}
};

size_t GCed::destructor_count = 0;

class NotGCed {};

class Mixin : public GarbageCollectedMixin {
 public:
  void Trace(Visitor*) const override {}
};

#define EXPOSE_DYNAMIC_FIELDS_METHODS                                  \
  using DynamicallySizedGarbageCollectedMixin::                        \
      AdditionalBytesForDynamicFields;                                 \
  using DynamicallySizedGarbageCollectedMixin::DynamicFieldsCount;     \
  using DynamicallySizedGarbageCollectedMixin::DynamicFieldAt;         \
  using DynamicallySizedGarbageCollectedMixin::FromDynamicFieldsArray; \
  using DynamicallySizedGarbageCollectedMixin::DynamicFieldsToArray

class NonEmptyDynamicGCed final
    : public GarbageCollected<NonEmptyDynamicGCed>,
      public DynamicallySizedGarbageCollectedMixin<NonEmptyDynamicGCed,
                                                   Member<GCed>> {
 public:
  EXPOSE_DYNAMIC_FIELDS_METHODS;

  void Trace(Visitor* v) const {
    USE(num_);
    DynamicallySizedGarbageCollectedMixin::TraceDynamicFields(v);
  }

 private:
  int num_ = 0;
};

class EmptyDynamicGCed final
    : public GarbageCollected<EmptyDynamicGCed>,
      public DynamicallySizedGarbageCollectedMixin<EmptyDynamicGCed,
                                                   Member<GCed>> {
 public:
  EXPOSE_DYNAMIC_FIELDS_METHODS;

  void Trace(Visitor* v) const {
    DynamicallySizedGarbageCollectedMixin::TraceDynamicFields(v);
  }
};

class VirtualDynamicGCed final
    : public GarbageCollected<VirtualDynamicGCed>,
      public DynamicallySizedGarbageCollectedMixin<VirtualDynamicGCed,
                                                   Member<GCed>>,
      public Mixin {
 public:
  EXPOSE_DYNAMIC_FIELDS_METHODS;

  void Trace(Visitor* v) const final {
    DynamicallySizedGarbageCollectedMixin::TraceDynamicFields(v);
    Mixin::Trace(v);
  }
};

static constexpr size_t kNumDynamicFields = 10;

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, Traits) {
  static_assert(IsGarbageCollectedTypeV<NonEmptyDynamicGCed>);
  static_assert(IsGarbageCollectedTypeV<EmptyDynamicGCed>);
  static_assert(IsGarbageCollectedTypeV<VirtualDynamicGCed>);

  static_assert(!IsGarbageCollectedMixinTypeV<NonEmptyDynamicGCed>);
  static_assert(!IsGarbageCollectedMixinTypeV<EmptyDynamicGCed>);
  static_assert(!IsGarbageCollectedMixinTypeV<VirtualDynamicGCed>);

  static_assert(IsTraceableV<NonEmptyDynamicGCed>);
  static_assert(IsTraceableV<EmptyDynamicGCed>);
  static_assert(IsTraceableV<VirtualDynamicGCed>);

  static_assert(std::is_trivially_destructible<NonEmptyDynamicGCed>::value);
  static_assert(std::is_trivially_destructible<EmptyDynamicGCed>::value);
  static_assert(std::is_trivially_destructible<VirtualDynamicGCed>::value);
}

namespace {

template <typename T>
void CheckAdditionalBytesForDynamicFields() {
  EXPECT_EQ(0u, T::AdditionalBytesForDynamicFields(0).value);

  EXPECT_EQ(sizeof(Member<GCed>) * kNumDynamicFields +
                (std::is_empty_v<T> ? -sizeof(T)
                                    : std::alignment_of_v<T> %
                                          std::alignment_of_v<Member<GCed>>),
            T::AdditionalBytesForDynamicFields(kNumDynamicFields).value);
}

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, AdditionalBytesForDynamicFields) {
  CheckAdditionalBytesForDynamicFields<NonEmptyDynamicGCed>();
  CheckAdditionalBytesForDynamicFields<EmptyDynamicGCed>();
  CheckAdditionalBytesForDynamicFields<VirtualDynamicGCed>();
}

namespace {

class GCedWithFieldAndArray final
    : public GarbageCollected<GCedWithFieldAndArray> {
 public:
  void Trace(Visitor* v) const {
    for (auto& member : members_) {
      v->Trace(member);
    }
  }

  int num_ = 0;
  Member<GCed> members_[kNumDynamicFields];
};

class GCedWithArray final : public GarbageCollected<GCedWithArray> {
 public:
  void Trace(Visitor* v) const {
    for (auto& member : members_) {
      v->Trace(member);
    }
  }

  Member<GCed> members_[kNumDynamicFields];
};

class VirtualGCedWithArray final
    : public GarbageCollected<VirtualGCedWithArray>,
      public Mixin {
 public:
  void Trace(Visitor* v) const final {
    Mixin::Trace(v);
    for (auto& member : members_) {
      v->Trace(member);
    }
  }

  Member<GCed> members_[kNumDynamicFields];
};

template <typename DynamicType, typename StaticType>
void CheckObjectSizes(AllocationHandle& allocation_handle) {
  EXPECT_EQ(RoundUp<kAllocationGranularity>(sizeof(DynamicType)),
            subtle::ObjectSizeTrait<DynamicType>::GetSize(
                *MakeGarbageCollected<DynamicType>(
                    allocation_handle,
                    DynamicType::AdditionalBytesForDynamicFields(0))));
  EXPECT_EQ(
      RoundUp<kAllocationGranularity>(
          sizeof(Member<GCed>) * kNumDynamicFields +
          ((std::is_empty_v<DynamicType> && !std::is_polymorphic_v<DynamicType>)
               ? 0
               : sizeof(DynamicType))),
      subtle::ObjectSizeTrait<DynamicType>::GetSize(
          *MakeGarbageCollected<DynamicType>(
              allocation_handle, DynamicType::AdditionalBytesForDynamicFields(
                                     kNumDynamicFields))));
  EXPECT_EQ(
      subtle::ObjectSizeTrait<StaticType>::GetSize(
          *MakeGarbageCollected<StaticType>(allocation_handle)),
      subtle::ObjectSizeTrait<DynamicType>::GetSize(
          *MakeGarbageCollected<DynamicType>(
              allocation_handle, DynamicType::AdditionalBytesForDynamicFields(
                                     kNumDynamicFields))));
}

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, ObjectSize) {
  CheckObjectSizes<NonEmptyDynamicGCed, GCedWithFieldAndArray>(
      GetAllocationHandle());
  CheckObjectSizes<EmptyDynamicGCed, GCedWithArray>(GetAllocationHandle());
  CheckObjectSizes<VirtualDynamicGCed, VirtualGCedWithArray>(
      GetAllocationHandle());
}

namespace {

template <typename T>
void CheckDynamicFieldCount(AllocationHandle& allocation_handle) {
  // Due to allocation granularity, we may get an extra field.
  T* obj = MakeGarbageCollected<T>(
      allocation_handle, T::AdditionalBytesForDynamicFields(kNumDynamicFields));
  size_t field_count = obj->DynamicFieldsCount();
  EXPECT_LE(kNumDynamicFields, field_count);
  EXPECT_LE(field_count - kNumDynamicFields, 1u);
}

}  // namespace
TEST_F(DynamicallySizedGarbageCollectedTest, DynamicFieldsCount) {
  CheckDynamicFieldCount<NonEmptyDynamicGCed>(GetAllocationHandle());
  CheckDynamicFieldCount<EmptyDynamicGCed>(GetAllocationHandle());
  CheckDynamicFieldCount<VirtualDynamicGCed>(GetAllocationHandle());
}

namespace {

template <typename DynamicType, typename StaticType>
void CheckMemberEquivalence(AllocationHandle& allocation_handle) {
  const DynamicType* const dynamic_obj = MakeGarbageCollected<DynamicType>(
      allocation_handle,
      DynamicType::AdditionalBytesForDynamicFields(kNumDynamicFields));
  const StaticType* const static_obj =
      MakeGarbageCollected<StaticType>(allocation_handle);
  for (size_t i = 0; i < kNumDynamicFields; ++i) {
    EXPECT_EQ(
        reinterpret_cast<const uint8_t*>(&dynamic_obj->DynamicFieldAt(i)) -
            reinterpret_cast<const uint8_t*>(dynamic_obj),
        reinterpret_cast<const uint8_t*>(&static_obj->members_[i]) -
            reinterpret_cast<const uint8_t*>(static_obj));
  }
}

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, DynamicFieldAt) {
  CheckMemberEquivalence<NonEmptyDynamicGCed, GCedWithFieldAndArray>(
      GetAllocationHandle());
  CheckMemberEquivalence<EmptyDynamicGCed, GCedWithArray>(
      GetAllocationHandle());
  CheckMemberEquivalence<VirtualDynamicGCed, VirtualGCedWithArray>(
      GetAllocationHandle());
}

namespace {

template <typename T>
void CheckToAndFromArray(AllocationHandle& allocation_handle) {
  T* obj = MakeGarbageCollected<T>(
      allocation_handle, T::AdditionalBytesForDynamicFields(kNumDynamicFields));
  EXPECT_EQ(obj, T::FromDynamicFieldsArray(obj->DynamicFieldsToArray()));
}

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, ToAndFromArray) {
  CheckToAndFromArray<NonEmptyDynamicGCed>(GetAllocationHandle());
  CheckToAndFromArray<EmptyDynamicGCed>(GetAllocationHandle());
  CheckToAndFromArray<VirtualDynamicGCed>(GetAllocationHandle());
}

namespace {

class NonGCedTraceableFinalizable final {
  CPPGC_DISALLOW_NEW();

 public:
  static size_t destructor_count;
  V8_INLINE NonGCedTraceableFinalizable& operator=(GCed* gced) {
    gced_ = gced;
    return *this;
  }
  ~NonGCedTraceableFinalizable() { ++destructor_count; }
  void Trace(Visitor* v) const { v->Trace(gced_); }

 private:
  Member<GCed> gced_;
};

// static
size_t NonGCedTraceableFinalizable::destructor_count = 0;

class FinalizableDynamicGCed final
    : public GarbageCollected<FinalizableDynamicGCed>,
      public DynamicallySizedGarbageCollectedMixin<
          FinalizableDynamicGCed, NonGCedTraceableFinalizable> {
 public:
  EXPOSE_DYNAMIC_FIELDS_METHODS;

  void Trace(Visitor* v) const {
    DynamicallySizedGarbageCollectedMixin::TraceDynamicFields(v);
  }
};

static_assert(!std::is_trivially_destructible<FinalizableDynamicGCed>::value);

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, Finalize) {
  NonGCedTraceableFinalizable::destructor_count = 0;
  Persistent<FinalizableDynamicGCed> obj =
      MakeGarbageCollected<FinalizableDynamicGCed>(
          GetAllocationHandle(),
          FinalizableDynamicGCed::AdditionalBytesForDynamicFields(
              kNumDynamicFields));
  size_t initial_fields_count = obj->DynamicFieldsCount();
  EXPECT_EQ(0u, NonGCedTraceableFinalizable::destructor_count);
  obj.Clear();
  PreciseGC();
  EXPECT_EQ(initial_fields_count,
            NonGCedTraceableFinalizable::destructor_count);
}

namespace {

template <typename DynamicType, typename StaticType>
void CheckTrace(testing::TestWithHeap& test,
                AllocationHandle& allocation_handle) {
  GCed::destructor_count = 0;
  Persistent<DynamicType> obj = MakeGarbageCollected<DynamicType>(
      allocation_handle,
      DynamicType::AdditionalBytesForDynamicFields(kNumDynamicFields));
  StaticType* members = obj->DynamicFieldsToArray();
  size_t fields_count = obj->DynamicFieldsCount();
  for (size_t i = 0; i < fields_count; ++i) {
    members[i] = MakeGarbageCollected<GCed>(allocation_handle);
  }
  EXPECT_EQ(0u, GCed::destructor_count);
  test.PreciseGC();
  EXPECT_EQ(0u, GCed::destructor_count);
  obj.Clear();
  test.PreciseGC();
  EXPECT_EQ(fields_count, GCed::destructor_count);
}

}  // namespace

TEST_F(DynamicallySizedGarbageCollectedTest, Trace) {
  CheckTrace<NonEmptyDynamicGCed, Member<GCed>>(*this, GetAllocationHandle());
  CheckTrace<EmptyDynamicGCed, Member<GCed>>(*this, GetAllocationHandle());
  CheckTrace<VirtualDynamicGCed, Member<GCed>>(*this, GetAllocationHandle());
  CheckTrace<FinalizableDynamicGCed, NonGCedTraceableFinalizable>(
      *this, GetAllocationHandle());
}

}  // namespace cppgc::internal
