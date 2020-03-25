// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/allocation.h"

#include <memory>

#include "include/cppgc/platform.h"
#include "src/base/page-allocator.h"
#include "src/heap/cppgc/heap.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {

TEST(AllocationTest, CreateAndDestroyHeap) {
  std::unique_ptr<Heap> heap{Heap::Create()};
}

namespace {

class InvokeCounter {
 public:
  static size_t callcount;
  static void Reset() { callcount = 0; }
  static void Invoke() { callcount++; }
};

size_t InvokeCounter::callcount;

class Foo : public GarbageCollected<Foo>, public InvokeCounter {
 public:
  Foo() { Reset(); }
  ~Foo() { Invoke(); }
};

}  // namespace

TEST(AllocationTest, AllocateAndReclaim) {
  std::unique_ptr<Heap> heap{Heap::Create()};
}

TEST(AllocationTest, MakeGarbageCollectedAndReclaim) {
  v8::base::PageAllocator page_allocator;
  InitializePlatform(&page_allocator);
  std::unique_ptr<Heap> heap{Heap::Create()};
  MakeGarbageCollected<Foo>(heap.get());
  EXPECT_EQ(0u, Foo::callcount);
  internal::Heap::From(heap.get())->CollectGarbage();
  EXPECT_EQ(1u, Foo::callcount);
}

namespace internal {}  // namespace internal
}  // namespace cppgc
