// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/heap/cppgc/tests.h"

#include <memory>

namespace cppgc {
namespace testing {

// static
std::unique_ptr<cppgc::PageAllocator> TestWithPlatform::page_allocator_;

// static
void TestWithPlatform::SetUpTestSuite() {
  page_allocator_ = std::make_unique<v8::base::PageAllocator>();
  cppgc::InitializePlatform(page_allocator_.get());
}

// static
void TestWithPlatform::TearDownTestSuite() {
  cppgc::ShutdownPlatform();
  page_allocator_.reset();
}

void TestWithHeap::SetUp() {
  TestWithPlatform::SetUp();
  heap_ = Heap::Create();
}

void TestWithHeap::TearDown() {
  heap_.reset();
  TestWithPlatform::TearDown();
}

void TestSupportingAllocationOnly::SetUp() {
  TestWithHeap::SetUp();
  always_allocate_ = std::make_unique<internal::Heap::AlwaysAllocateScope>(
      internal::Heap::From(GetHeap()));
}

void TestSupportingAllocationOnly::TearDown() {
  always_allocate_.reset();
  TestWithHeap::TearDown();
}

}  // namespace testing
}  // namespace cppgc
