// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_LARGE_PAGE_INL_H_
#define V8_HEAP_LARGE_PAGE_INL_H_

#include "src/heap/large-page.h"
#include "src/heap/memory-chunk-inl.h"

namespace v8 {
namespace internal {

// static
LargePage* LargePage::FromHeapObject(Tagged<HeapObject> o) {
  DCHECK(!V8_ENABLE_THIRD_PARTY_HEAP_BOOL);
  return cast(MemoryChunk::FromHeapObject(o));
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_LARGE_PAGE_INL_H_
