// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_CHUNK_HEADER_INL_H_
#define V8_HEAP_MEMORY_CHUNK_HEADER_INL_H_

#include "src/heap/memory-chunk-header.h"
#include "src/heap/memory-chunk-layout.h"

namespace v8 {
namespace internal {

V8_INLINE Heap* MemoryChunkHeader::GetHeap() {
  // Access the heap using MemoryChunkLayout to avoid including too many
  // headers.
  base::Address memory_chunk = reinterpret_cast<base::Address>(MemoryChunk());
  base::Address heap_address = memory_chunk + MemoryChunkLayout::kHeapOffset;
  Heap* heap = *reinterpret_cast<Heap**>(heap_address);
  DCHECK_NOT_NULL(heap);
  return heap;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MEMORY_CHUNK_HEADER_INL_H_
