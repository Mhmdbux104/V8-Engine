// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/ast/ast-value-factory.h"
#include "src/ast/ast.h"
#include "src/common/assert-scope.h"
#include "src/common/globals.h"
#include "src/handles/handles-inl.h"
#include "src/handles/handles.h"
#include "src/heap/local-factory-inl.h"
#include "src/parsing/rewriter.h"
#include "src/strings/unicode-inl.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

using HeapAllocatorTest = TestWithIsolate;

TEST_F(HeapAllocatorTest, ReallocateLargePage) {
  HeapAllocator* allocator = i_isolate()->main_thread_local_heap()->allocator();
  constexpr size_t kInitialSize = 512 * KB;
  Tagged<HeapObject> object =
      allocator->AllocateRaw(kInitialSize, AllocationType::kYoung)
          .ToObjectChecked();
  CHECK(
      allocator->TryRealloc(object->address(), kInitialSize, kInitialSize * 2));
}

}  // namespace internal
}  // namespace v8
