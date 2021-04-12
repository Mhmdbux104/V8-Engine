// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_ALLOCATION_BUILDER_CC_
#define V8_COMPILER_ALLOCATION_BUILDER_CC_

#include "src/compiler/allocation-builder.h"

#include "src/heap/heap-inl.h"

namespace v8 {
namespace internal {
namespace compiler {

void AllocationBuilder::AssertValidSize(int size, AllocationType allocation) {
  DCHECK_LE(size, Heap::MaxRegularHeapObjectSize(allocation));
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_ALLOCATION_BUILDER_CC_
