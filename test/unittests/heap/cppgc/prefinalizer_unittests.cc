// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/prefinalizer.h"

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap.h"
#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class PrefinalizerTest : public testing::TestWithHeap {
 public:
  void PreciseGC() {
    internal::Heap::From(GetHeap())->CollectGarbage(
        {Heap::GCConfig::StackState::kEmpty});
  }

 private:
  void TearDown() override {
    internal::Heap::From(GetHeap())->CollectGarbage();
    TestWithHeap::TearDown();
  }
};

class GCed : public GarbageCollected<GCed> {
  USING_PRE_FINALIZER(GCed, preFinalizer);

 public:
  void preFinalizer() { ++prefinalizer_callcount; }

  static size_t prefinalizer_callcount;
};
size_t GCed::prefinalizer_callcount = 0;

}  // namespace

TEST_F(PrefinalizerTest, PrefinalizerCalledOnDeadObject) {
  GCed::prefinalizer_callcount = 0;
  auto* object = MakeGarbageCollected<GCed>(GetHeap());
  USE(object);
  EXPECT_EQ(0u, GCed::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, GCed::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, GCed::prefinalizer_callcount);
}

TEST_F(PrefinalizerTest, PrefinalizerNotCalledOnLiveObject) {
  GCed::prefinalizer_callcount = 0;
  auto* object = MakeGarbageCollected<GCed>(GetHeap());
  HeapObjectHeader::FromPayload(object).TryMarkAtomic();
  EXPECT_EQ(0u, GCed::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(0u, GCed::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, GCed::prefinalizer_callcount);
}

namespace {

class Mixin : public GarbageCollectedMixin {
  USING_PRE_FINALIZER(Mixin, preFinalizer);

 public:
  void preFinalizer() { ++prefinalizer_callcount; }

  static size_t prefinalizer_callcount;
};
size_t Mixin::prefinalizer_callcount = 0;

class GCedWithMixin : public GarbageCollected<GCedWithMixin>, public Mixin {
  USING_GARBAGE_COLLECTED_MIXIN();
};

}  // namespace

TEST_F(PrefinalizerTest, PrefinalizerCalledOnDeadMixinObject) {
  Mixin::prefinalizer_callcount = 0;
  auto* object = MakeGarbageCollected<GCedWithMixin>(GetHeap());
  USE(object);
  EXPECT_EQ(0u, Mixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, Mixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, Mixin::prefinalizer_callcount);
}

TEST_F(PrefinalizerTest, PrefinalizerNotCalledOnLiveMixinObject) {
  Mixin::prefinalizer_callcount = 0;
  auto* object = MakeGarbageCollected<GCedWithMixin>(GetHeap());
  HeapObjectHeader::FromPayload(object).TryMarkAtomic();
  EXPECT_EQ(0u, Mixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(0u, Mixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(1u, Mixin::prefinalizer_callcount);
}

namespace {

class BaseMixin : public GarbageCollectedMixin {
  USING_PRE_FINALIZER(BaseMixin, preFinalizer);

 public:
  void preFinalizer() {
    EXPECT_EQ(2u, prefinalizer_callcount);
    ++prefinalizer_callcount;
  }

  static size_t prefinalizer_callcount;
};
size_t BaseMixin::prefinalizer_callcount = 0;

class InheritingMixin : public BaseMixin {
  USING_PRE_FINALIZER(InheritingMixin, preFinalizer);

 public:
  void preFinalizer() {
    EXPECT_EQ(1u, prefinalizer_callcount);
    ++prefinalizer_callcount;
  }
};

class GCedWithMixins : public GarbageCollected<GCedWithMixins>,
                       public InheritingMixin {
  USING_GARBAGE_COLLECTED_MIXIN();
  USING_PRE_FINALIZER(GCedWithMixins, preFinalizer);

 public:
  void preFinalizer() {
    EXPECT_EQ(0u, prefinalizer_callcount);
    ++prefinalizer_callcount;
  }
};

}  // namespace

TEST_F(PrefinalizerTest, PrefinalizerInvocationPreservesOrder) {
  BaseMixin::prefinalizer_callcount = 0;
  auto* object = MakeGarbageCollected<GCedWithMixins>(GetHeap());
  USE(object);
  EXPECT_EQ(0u, BaseMixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(3u, BaseMixin::prefinalizer_callcount);
  PreciseGC();
  EXPECT_EQ(3u, BaseMixin::prefinalizer_callcount);
}

namespace {

class AllocatingPrefinalizer : public GarbageCollected<AllocatingPrefinalizer> {
  USING_PRE_FINALIZER(AllocatingPrefinalizer, preFinalizer);

 public:
  explicit AllocatingPrefinalizer(cppgc::Heap* heap) : heap_(heap) {}
  void preFinalizer() { MakeGarbageCollected<GCed>(heap_); }

 private:
  cppgc::Heap* heap_;
};
}  // namespace

#ifdef DEBUG

TEST_F(PrefinalizerTest, PrefinalizerFailsOnAllcoation) {
  auto* object =
      MakeGarbageCollected<AllocatingPrefinalizer>(GetHeap(), GetHeap());
  USE(object);
  EXPECT_DEATH_IF_SUPPORTED(PreciseGC(), "");
}

#endif  // DEBUG

}  // namespace internal
}  // namespace cppgc
