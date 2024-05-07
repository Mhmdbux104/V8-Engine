// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/guarded-page.h"

namespace v8 {
namespace internal {

GuardedPageMetadata::GuardedPageMetadata(Heap* heap, BaseSpace* space,
                                         Address area_start, Address area_end)
    : MutablePageMetadata(heap, space, kPageSize, area_start, area_end,
                          VirtualMemory(), PageSize::kRegular) {
  list_node().Initialize();
}

MemoryChunk::MainThreadFlags GuardedPageMetadata::InitialFlags() const {
  return MutablePageMetadata::InitialFlags(Executability::NOT_EXECUTABLE) |
         MemoryChunk::IS_GUARDED | MemoryChunk::EVACUATION_CANDIDATE;
}

}  // namespace internal
}  // namespace v8
