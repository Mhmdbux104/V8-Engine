// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_CHUNK_INL_H_
#define V8_HEAP_MEMORY_CHUNK_INL_H_

#include "src/heap/memory-chunk.h"
// Include the non-inl header before the rest of the headers.

#include "src/execution/isolate-current.h"
#include "src/heap/memory-chunk-metadata.h"
#include "src/sandbox/check.h"

namespace v8 {
namespace internal {

MemoryChunkMetadata* MemoryChunk::Metadata(const Isolate* isolate) {
  // If this changes, we also need to update
  // CodeStubAssembler::PageMetadataFromMemoryChunk
#ifdef V8_ENABLE_SANDBOX
  DCHECK_LT(metadata_index_,
            MemoryChunkConstants::kMetadataPointerTableSizeMask);
  IsolateGroup::MemoryChunkMetadataTableEntry* metadata_pointer_table =
      IsolateGroup::current()->metadata_pointer_table();
  auto metadata_entry = metadata_pointer_table
      [metadata_index_ & MemoryChunkConstants::kMetadataPointerTableSizeMask];
  metadata_entry.CheckIfMetadataAccessibleFromIsolate(isolate);
  MemoryChunkMetadata* metadata = metadata_entry.metadata();
  // Check that the Metadata belongs to this Chunk, since an attacker with write
  // inside the sandbox could've swapped the index.
  SBXCHECK_EQ(metadata->Chunk(), this);
  return metadata;
#else
  return metadata_;
#endif
}

const MemoryChunkMetadata* MemoryChunk::Metadata(const Isolate* isolate) const {
  return const_cast<MemoryChunk*>(this)->Metadata(isolate);
}

MemoryChunkMetadata* MemoryChunk::Metadata() {
  return const_cast<MemoryChunk*>(this)->Metadata(Isolate::Current());
}

const MemoryChunkMetadata* MemoryChunk::Metadata() const {
  return const_cast<MemoryChunk*>(this)->Metadata();
}

Heap* MemoryChunk::GetHeap() { return Metadata(Isolate::Current())->heap(); }

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MEMORY_CHUNK_INL_H_
