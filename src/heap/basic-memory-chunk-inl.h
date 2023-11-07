// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_
#define V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_

#include "src/common/ptr-compr-inl.h"
#include "src/heap/basic-memory-chunk.h"

namespace v8 {
namespace internal {

Address BasicMemoryChunk::HeaderAddress(Address chunk) {
  auto aux_data = PtrComprAuxData(chunk);
  DCHECK_EQ(aux_data.second & BasicMemoryChunk::kAlignmentMask2, 0);
  size_t aux_index = aux_data.second / BasicMemoryChunk::kAlignment;
  return aux_data.first + kHeaderPageSize * aux_index;
}

// static
Address BasicMemoryChunk::BaseAddress(Address a) {
  return HeaderAddress(a & ~kAlignmentMask2);
}

// static
BasicMemoryChunk* BasicMemoryChunk::FromAddress(Address a) {
  DCHECK(!V8_ENABLE_THIRD_PARTY_HEAP_BOOL);
  return reinterpret_cast<BasicMemoryChunk*>(BaseAddress(a));
}

// static
BasicMemoryChunk* BasicMemoryChunk::FromHeapObject(Tagged<HeapObject> o) {
  DCHECK(!V8_ENABLE_THIRD_PARTY_HEAP_BOOL);
  return FromAddress(o.ptr());
}

// static
void BasicMemoryChunk::UpdateHighWaterMark(Address mark) {
  if (mark == kNullAddress) return;
  // Need to subtract one from the mark because when a chunk is full the
  // top points to the next address after the chunk, which effectively belongs
  // to another chunk. See the comment to Page::FromAllocationAreaAddress.
  BasicMemoryChunk* chunk = BasicMemoryChunk::FromAddress(mark - 1);
  intptr_t new_mark = static_cast<intptr_t>(mark - chunk->address());
  intptr_t old_mark = chunk->high_water_mark_.load(std::memory_order_relaxed);
  while ((new_mark > old_mark) &&
         !chunk->high_water_mark_.compare_exchange_weak(
             old_mark, new_mark, std::memory_order_acq_rel)) {
  }
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_
