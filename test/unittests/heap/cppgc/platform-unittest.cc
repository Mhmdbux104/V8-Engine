// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/platform.h"

#include "src/base/logging.h"
#include "src/base/page-allocator.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

TEST(OOMAwarePageAllocatorDeathTest, DefaultOutOfMemoryHandlerCrashes) {
  v8::base::PageAllocator raw_allocator;
  OOMAwarePageAllocator allocator(raw_allocator);
  EXPECT_DEATH_IF_SUPPORTED(allocator.FatalOutOfMemory(), "");
}

namespace {

void CustomHandler(const std::string&, const SourceLocation&, HeapBase*) {
  FATAL("cust0m h4ndl3r");
}

}  // namespace

TEST(OOMAwarePageAllocatorDeathTest, CustomOOMHandlerCrasher) {
  v8::base::PageAllocator raw_allocator;
  OOMAwarePageAllocator allocator(raw_allocator);
  allocator.set_oom_handler(&CustomHandler);
  EXPECT_DEATH_IF_SUPPORTED(allocator.FatalOutOfMemory(), "cust0m h4ndl3r");
}

}  // namespace internal
}  // namespace cppgc
