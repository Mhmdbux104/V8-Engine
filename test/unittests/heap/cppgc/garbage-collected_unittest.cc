// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/garbage-collected.h"

#include "include/cppgc/allocation.h"
#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class GCed : public GarbageCollected<GCed> {};
class NotGCed {};
class Mixin : public GarbageCollectedMixin {
 public:
  using GarbageCollectedMixin::GetObjectStart;
};
class GCedWithMixin : public GarbageCollected<GCedWithMixin>, public Mixin {
  USING_GARBAGE_COLLECTED_MIXIN(GCedWithMixin);
};
class OtherMixin : public GarbageCollectedMixin {};
class MergedMixins : public Mixin, public OtherMixin {
  MERGE_GARBAGE_COLLECTED_MIXINS();
};
class GCWithMergedMixins : public GCed, public MergedMixins {
  USING_GARBAGE_COLLECTED_MIXIN(GCWithMergedMixins);
};

class GarbageCollectedTestWithHeap : public testing::TestWithHeap {};

}  // namespace

TEST(GarbageCollectedTest, GarbageCollectedTrait) {
  EXPECT_FALSE(IsGarbageCollectedType<int>::value);
  EXPECT_FALSE(IsGarbageCollectedType<NotGCed>::value);
  EXPECT_TRUE(IsGarbageCollectedType<GCed>::value);
  EXPECT_TRUE(IsGarbageCollectedType<Mixin>::value);
  EXPECT_TRUE(IsGarbageCollectedType<GCedWithMixin>::value);
  EXPECT_TRUE(IsGarbageCollectedType<MergedMixins>::value);
  EXPECT_TRUE(IsGarbageCollectedType<GCWithMergedMixins>::value);
}

TEST(GarbageCollectedTest, GarbageCollectedMixinTrait) {
  EXPECT_FALSE(IsGarbageCollectedMixinType<int>::value);
  EXPECT_FALSE(IsGarbageCollectedMixinType<GCed>::value);
  EXPECT_FALSE(IsGarbageCollectedMixinType<NotGCed>::value);
  EXPECT_TRUE(IsGarbageCollectedMixinType<Mixin>::value);
  EXPECT_TRUE(IsGarbageCollectedMixinType<GCedWithMixin>::value);
  EXPECT_TRUE(IsGarbageCollectedMixinType<MergedMixins>::value);
  EXPECT_TRUE(IsGarbageCollectedMixinType<GCWithMergedMixins>::value);
}

TEST_F(GarbageCollectedTestWithHeap, GetObjectStartReturnsCorrentAddress) {
  GCed* gced = MakeGarbageCollected<GCed>(GetHeap());
  GCedWithMixin* gced_with_mixin =
      MakeGarbageCollected<GCedWithMixin>(GetHeap());
  EXPECT_EQ(gced_with_mixin,
            static_cast<Mixin*>(gced_with_mixin)->GetObjectStart());
  EXPECT_NE(gced, static_cast<Mixin*>(gced_with_mixin)->GetObjectStart());
}
}  // namespace internal
}  // namespace cppgc
