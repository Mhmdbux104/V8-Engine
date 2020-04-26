// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-page.h"

#include <algorithm>

#include "include/cppgc/allocation.h"
#include "include/cppgc/internal/accessors.h"
#include "include/cppgc/persistent.h"
#include "src/base/macros.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/page-memory-inl.h"
#include "src/heap/cppgc/raw-heap.h"

#include "test/unittests/heap/cppgc/tests.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class PageTest : public testing::TestWithHeap {
 public:
  RawHeap& GetRawHeap() { return Heap::From(GetHeap())->GetRawHeap(); }
};

template <size_t Size>
class GCed : public GarbageCollected<GCed<Size>> {
 public:
  virtual void Trace(cppgc::Visitor*) const {}
  char array[Size];
};

}  // namespace

TEST_F(PageTest, GetHeapForAllocatedObject) {
  auto* gced = MakeGarbageCollected<GCed<1>>(GetHeap());
  EXPECT_EQ(GetHeap(), GetHeapFromPayload(gced));
}

TEST_F(PageTest, ArenaIndexing) {
  RawHeap& heap = GetRawHeap();
  size_t arena = 0u;
  for (const auto& ptr : heap) {
    EXPECT_EQ(ptr.get(),
              heap.Arena(static_cast<cppgc::Heap::ArenaType>(arena)));
    EXPECT_EQ(&heap, ptr.get()->GetRawHeap());
    EXPECT_EQ(arena, ptr->Index());
    ++arena;
  }
  EXPECT_EQ(arena,
            static_cast<size_t>(cppgc::Heap::ArenaType::kFirstUserDefined));
}

TEST_F(PageTest, PredefinedArenas) {
  using ArenaType = RawHeap::ArenaType;
  RawHeap& heap = GetRawHeap();
  {
    auto* gced = MakeGarbageCollected<GCed<1>>(GetHeap());
    BaseArena* arena = NormalPage::FromPayload(gced)->GetArena();
    EXPECT_EQ(heap.Arena(ArenaType::kNormal1), arena);
    EXPECT_EQ(0u, arena->Index());
    EXPECT_FALSE(arena->IsLarge());
  }
  {
    auto* gced = MakeGarbageCollected<GCed<32>>(GetHeap());
    BaseArena* arena = NormalPage::FromPayload(gced)->GetArena();
    EXPECT_EQ(heap.Arena(ArenaType::kNormal2), arena);
    EXPECT_EQ(1u, arena->Index());
    EXPECT_FALSE(arena->IsLarge());
  }
  {
    auto* gced = MakeGarbageCollected<GCed<64>>(GetHeap());
    BaseArena* arena = NormalPage::FromPayload(gced)->GetArena();
    EXPECT_EQ(heap.Arena(ArenaType::kNormal3), arena);
    EXPECT_EQ(2u, arena->Index());
    EXPECT_FALSE(arena->IsLarge());
  }
  {
    auto* gced = MakeGarbageCollected<GCed<128>>(GetHeap());
    BaseArena* arena = NormalPage::FromPayload(gced)->GetArena();
    EXPECT_EQ(heap.Arena(ArenaType::kNormal4), arena);
    EXPECT_EQ(3u, arena->Index());
    EXPECT_FALSE(arena->IsLarge());
  }
  {
    auto* gced =
        MakeGarbageCollected<GCed<2 * kLargeObjectSizeThreshold>>(GetHeap());
    BaseArena* arena = NormalPage::FromPayload(gced)->GetArena();
    EXPECT_EQ(heap.Arena(ArenaType::kLarge), arena);
    EXPECT_EQ(4u, arena->Index());
    EXPECT_TRUE(arena->IsLarge());
  }
}

TEST_F(PageTest, NormalPageIndexing) {
  using ArenaType = RawHeap::ArenaType;
  constexpr size_t kExpectedNumberOfPages = 10u;
  constexpr size_t kObjectSize = 8u;
  using Type = GCed<kObjectSize>;
  static const size_t kNumberOfObjects =
      (kExpectedNumberOfPages * NormalPage::PayloadSize() /
       (sizeof(Type) + sizeof(HeapObjectHeader)));

  std::vector<Persistent<Type>> persistents(kNumberOfObjects);
  for (auto& p : persistents) {
    p = MakeGarbageCollected<Type>(GetHeap());
  }

  const RawHeap& heap = GetRawHeap();
  const BaseArena* arena = heap.Arena(ArenaType::kNormal1);
  EXPECT_EQ(kExpectedNumberOfPages, arena->size());

  size_t page_n = 0;
  for (const BasePage* page : *arena) {
    EXPECT_FALSE(page->IsLarge());
    EXPECT_EQ(arena, page->GetArena());
    ++page_n;
  }
  EXPECT_EQ(page_n, arena->size());
}

TEST_F(PageTest, LargePageIndexing) {
  using ArenaType = RawHeap::ArenaType;
  constexpr size_t kExpectedNumberOfPages = 10u;
  constexpr size_t kObjectSize = 2 * kLargeObjectSizeThreshold;
  using Type = GCed<kObjectSize>;
  const size_t kNumberOfObjects = kExpectedNumberOfPages;

  std::vector<Persistent<Type>> persistents(kNumberOfObjects);
  for (auto& p : persistents) {
    p = MakeGarbageCollected<Type>(GetHeap());
  }

  const RawHeap& heap = GetRawHeap();
  const BaseArena* arena = heap.Arena(ArenaType::kLarge);
  EXPECT_EQ(kExpectedNumberOfPages, arena->size());

  size_t page_n = 0;
  for (const BasePage* page : *arena) {
    EXPECT_TRUE(page->IsLarge());
    ++page_n;
  }
  EXPECT_EQ(page_n, arena->size());
}

TEST_F(PageTest, HeapObjectHeaderOnBasePageIndexing) {
  constexpr size_t kObjectSize = 8;
  using Type = GCed<kObjectSize>;
  const size_t kNumberOfObjects =
      NormalPage::PayloadSize() / (sizeof(Type) + sizeof(HeapObjectHeader));
  const size_t kLeftSpace =
      NormalPage::PayloadSize() % (sizeof(Type) + sizeof(HeapObjectHeader));

  std::vector<Persistent<Type>> persistents(kNumberOfObjects);
  for (auto& p : persistents) {
    p = MakeGarbageCollected<Type>(GetHeap());
  }

  const auto* page =
      static_cast<NormalPage*>(BasePage::FromPayload(persistents[0].Get()));
  size_t size = 0;
  size_t num = 0;
  for (const HeapObjectHeader& header : *page) {
    EXPECT_EQ(reinterpret_cast<Address>(persistents[num].Get()),
              header.Payload());
    size += header.GetSize();
    ++num;
  }
  EXPECT_EQ(num, persistents.size());
  EXPECT_EQ(size + kLeftSpace, NormalPage::PayloadSize());
}

TEST_F(PageTest, HeapObjectHeaderOnLargePageIndexing) {
  constexpr size_t kObjectSize = 2 * kLargeObjectSizeThreshold;
  using Type = GCed<kObjectSize>;
  auto* gced = MakeGarbageCollected<Type>(GetHeap());

  const auto* page = static_cast<LargePage*>(BasePage::FromPayload(gced));
  const size_t expected_payload_size =
      RoundUp(sizeof(Type) + sizeof(HeapObjectHeader), kAllocationGranularity);
  EXPECT_EQ(expected_payload_size, page->PayloadSize());

  const HeapObjectHeader* header = page->ObjectHeader();
  EXPECT_EQ(reinterpret_cast<Address>(gced), header->Payload());
}

TEST_F(PageTest, NormalPageCreationDestruction) {
  RawHeap& heap = GetRawHeap();
  const PageBackend* backend = Heap::From(GetHeap())->GetPageBackend();
  auto* arena =
      static_cast<NormalPageArena*>(heap.Arena(RawHeap::ArenaType::kNormal1));
  auto* page = NormalPage::Create(arena);
  EXPECT_NE(arena->end(), std::find(arena->begin(), arena->end(), page));
  EXPECT_TRUE(arena->GetFreeList().Contains(
      {page->PayloadStart(), page->PayloadSize()}));
  EXPECT_NE(nullptr, backend->Lookup(page->PayloadStart()));

  arena->GetFreeList().Clear();
  EXPECT_FALSE(arena->GetFreeList().Contains(
      {page->PayloadStart(), page->PayloadSize()}));
  arena->RemovePage(page);
  EXPECT_EQ(arena->end(), std::find(arena->begin(), arena->end(), page));
  NormalPage::Destroy(page);
  EXPECT_EQ(nullptr, backend->Lookup(page->PayloadStart()));
}

TEST_F(PageTest, LargePageCreationDestruction) {
  constexpr size_t kObjectSize = 2 * kLargeObjectSizeThreshold;
  RawHeap& heap = GetRawHeap();
  const PageBackend* backend = Heap::From(GetHeap())->GetPageBackend();
  auto* arena =
      static_cast<LargePageArena*>(heap.Arena(RawHeap::ArenaType::kLarge));
  auto* page = LargePage::Create(arena, kObjectSize);
  EXPECT_NE(arena->end(), std::find(arena->begin(), arena->end(), page));
  EXPECT_NE(nullptr, backend->Lookup(page->PayloadStart()));

  arena->RemovePage(page);
  EXPECT_EQ(arena->end(), std::find(arena->begin(), arena->end(), page));
  LargePage::Destroy(page);
  EXPECT_EQ(nullptr, backend->Lookup(page->PayloadStart()));
}

#if DEBUG
TEST_F(PageTest, UnsweptPageDestruction) {
  RawHeap& heap = GetRawHeap();
  {
    auto* arena =
        static_cast<NormalPageArena*>(heap.Arena(RawHeap::ArenaType::kNormal1));
    auto* page = NormalPage::Create(arena);
    EXPECT_DEATH_IF_SUPPORTED(NormalPage::Destroy(page), "");
  }
  {
    auto* arena =
        static_cast<LargePageArena*>(heap.Arena(RawHeap::ArenaType::kLarge));
    auto* page = LargePage::Create(arena, 2 * kLargeObjectSizeThreshold);
    EXPECT_DEATH_IF_SUPPORTED(LargePage::Destroy(page), "");
  }
}
#endif

}  // namespace internal
}  // namespace cppgc
