// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/member.h"
#include "src/heap/cppgc/member_traits.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

struct GCed : GarbageCollected<GCed> {};

// Compile tests.
static_assert(!IsWeak<Member<GCed>>::value, "Member is always strong.");
static_assert(IsWeak<WeakMember<GCed>>::value, "WeakMember is always weak.");

struct CustomWriteBarrierPolicy {
  static size_t WriteBarrierTriggered;
  static void WriteBarrier(const void* slot, const void* value) {
    ++WriteBarrierTriggered;
  }
};
size_t CustomWriteBarrierPolicy::WriteBarrierTriggered = 0;

using MemberWithCustomBarrier =
    BasicStrongMember<GCed, CustomWriteBarrierPolicy>;

template <template <typename> class Member>
void EmptyTest() {
  {
    Member<GCed> empty;
    EXPECT_EQ(nullptr, empty.Get());
    EXPECT_EQ(nullptr, empty.Release());
  }
  {
    Member<GCed> empty = nullptr;
    EXPECT_EQ(nullptr, empty.Get());
    EXPECT_EQ(nullptr, empty.Release());
  }
}

TEST(MemberTest, Empty) {
  EmptyTest<Member>();
  EmptyTest<WeakMember>();
  EmptyTest<UntracedMember>();
}

template <template <typename> class Member>
void ClearTest() {
  GCed gced;
  Member<GCed> member = &gced;
  EXPECT_NE(nullptr, member.Get());
  member.Clear();
  EXPECT_EQ(nullptr, member.Get());
}

TEST(MemberTest, Clear) {
  ClearTest<Member>();
  ClearTest<WeakMember>();
  ClearTest<UntracedMember>();
}

template <template <typename> class Member>
void ReleaseTest() {
  GCed gced;
  Member<GCed> member = &gced;
  EXPECT_NE(nullptr, member.Get());
  GCed* raw = member.Release();
  EXPECT_EQ(&gced, raw);
  EXPECT_EQ(nullptr, member.Get());
}

TEST(MemberTest, Release) {
  ReleaseTest<Member>();
  ReleaseTest<WeakMember>();
  ReleaseTest<UntracedMember>();
}

template <template <typename> class Member1, template <typename> class Member2>
void SwapTest() {
  GCed gced1, gced2;
  Member1<GCed> member1 = &gced1;
  Member2<GCed> member2 = &gced2;
  EXPECT_EQ(&gced1, member1.Get());
  EXPECT_EQ(&gced2, member2.Get());
  member1.Swap(member2);
  EXPECT_EQ(&gced2, member1.Get());
  EXPECT_EQ(&gced1, member2.Get());
}

TEST(MemberTest, Swap) {
  SwapTest<Member, Member>();
  SwapTest<Member, WeakMember>();
  SwapTest<Member, UntracedMember>();
  SwapTest<WeakMember, Member>();
  SwapTest<WeakMember, WeakMember>();
  SwapTest<WeakMember, UntracedMember>();
  SwapTest<UntracedMember, Member>();
  SwapTest<UntracedMember, WeakMember>();
  SwapTest<UntracedMember, UntracedMember>();
}

template <template <typename> class Member1, template <typename> class Member2>
void HeterogeneousConversionTest() {
  {
    GCed gced;
    Member1<GCed> member1 = &gced;
    Member2<GCed> member2 = member1;
    EXPECT_EQ(member1.Get(), member2.Get());
  }
  {
    GCed gced;
    Member1<GCed> member1 = &gced;
    Member2<GCed> member2;
    member2 = member1;
    EXPECT_EQ(member1.Get(), member2.Get());
  }
}

TEST(MemberTest, HeterogeneousInterface) {
  HeterogeneousConversionTest<Member, Member>();
  HeterogeneousConversionTest<Member, WeakMember>();
  HeterogeneousConversionTest<Member, UntracedMember>();
  HeterogeneousConversionTest<WeakMember, Member>();
  HeterogeneousConversionTest<WeakMember, WeakMember>();
  HeterogeneousConversionTest<WeakMember, UntracedMember>();
  HeterogeneousConversionTest<UntracedMember, Member>();
  HeterogeneousConversionTest<UntracedMember, WeakMember>();
  HeterogeneousConversionTest<UntracedMember, UntracedMember>();
}

template <template <typename> class Member1, template <typename> class Member2>
void EqualityTest() {
  {
    GCed gced;
    Member1<GCed> member1 = &gced;
    Member2<GCed> member2 = &gced;
    EXPECT_TRUE(member1 == member2);
    EXPECT_FALSE(member1 != member2);
    member2 = member1;
    EXPECT_TRUE(member1 == member2);
    EXPECT_FALSE(member1 != member2);
  }
  {
    GCed gced1;
    GCed gced2;
    Member1<GCed> member1 = &gced1;
    Member2<GCed> member2 = &gced2;
    EXPECT_TRUE(member1 != member2);
    EXPECT_FALSE(member1 == member2);
  }
}

TEST(MemberTest, EqualityTest) {
  EqualityTest<Member, Member>();
  EqualityTest<Member, WeakMember>();
  EqualityTest<Member, UntracedMember>();
  EqualityTest<WeakMember, Member>();
  EqualityTest<WeakMember, WeakMember>();
  EqualityTest<WeakMember, UntracedMember>();
  EqualityTest<UntracedMember, Member>();
  EqualityTest<UntracedMember, WeakMember>();
  EqualityTest<UntracedMember, UntracedMember>();
}

TEST(MemberTest, WriteBarrierTriggered) {
  CustomWriteBarrierPolicy::WriteBarrierTriggered = 0;
  GCed gced;
  MemberWithCustomBarrier member1 = &gced;
  // No barrier for initializing writes.
  EXPECT_EQ(0u, CustomWriteBarrierPolicy::WriteBarrierTriggered);
  member1 = &gced;
  EXPECT_EQ(1u, CustomWriteBarrierPolicy::WriteBarrierTriggered);
  member1 = nullptr;
  EXPECT_EQ(1u, CustomWriteBarrierPolicy::WriteBarrierTriggered);
  MemberWithCustomBarrier member2 = nullptr;
  // No barrier for initializing writes.
  EXPECT_EQ(1u, CustomWriteBarrierPolicy::WriteBarrierTriggered);
  member2.Swap(member1);
  EXPECT_EQ(3u, CustomWriteBarrierPolicy::WriteBarrierTriggered);
}

}  // namespace internal
}  // namespace cppgc
