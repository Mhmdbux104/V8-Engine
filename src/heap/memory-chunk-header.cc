// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/memory-chunk-header.h"

#include "src/heap/base-space.h"
#include "src/heap/basic-memory-chunk.h"

namespace v8 {
namespace internal {

#ifdef THREAD_SANITIZER

bool MemoryChunkHeader::InReadOnlySpace() const {
  // This is needed because TSAN does not process the memory fence
  // emitted after page initialization.
  MemoryChunk()->SynchronizedHeapLoad();
  return IsFlagSet(READ_ONLY_HEAP);
}

#endif  // THREAD_SANITIZER

#ifdef DEBUG

bool MemoryChunkHeader::IsTrusted() const {
  bool is_trusted = IsFlagSet(IS_TRUSTED);
  DCHECK_EQ(is_trusted,
            MemoryChunk()->owner()->identity() == TRUSTED_SPACE ||
                MemoryChunk()->owner()->identity() == TRUSTED_LO_SPACE);
  return is_trusted;
}

#endif  // DEBUG

Heap* MemoryChunkHeader::GetHeap() { return MemoryChunk()->heap(); }

void MemoryChunkHeader::SetOldGenerationPageFlags(MarkingMode marking_mode,
                                                  bool in_shared_space) {
  if (marking_mode == MarkingMode::kMajorMarking) {
    SetFlag(MemoryChunkHeader::POINTERS_TO_HERE_ARE_INTERESTING);
    SetFlag(MemoryChunkHeader::POINTERS_FROM_HERE_ARE_INTERESTING);
    SetFlag(MemoryChunkHeader::INCREMENTAL_MARKING);
  } else if (in_shared_space) {
    // We need to track pointers into the SHARED_SPACE for OLD_TO_SHARED.
    SetFlag(MemoryChunkHeader::POINTERS_TO_HERE_ARE_INTERESTING);
    // No need to track OLD_TO_NEW or OLD_TO_SHARED within the shared space.
    ClearFlag(MemoryChunkHeader::POINTERS_FROM_HERE_ARE_INTERESTING);
    ClearFlag(MemoryChunkHeader::INCREMENTAL_MARKING);
  } else {
    ClearFlag(MemoryChunkHeader::POINTERS_TO_HERE_ARE_INTERESTING);
    SetFlag(MemoryChunkHeader::POINTERS_FROM_HERE_ARE_INTERESTING);
    if (marking_mode == MarkingMode::kMinorMarking) {
      SetFlag(MemoryChunkHeader::INCREMENTAL_MARKING);
    } else {
      ClearFlags(MemoryChunkHeader::INCREMENTAL_MARKING);
    }
  }
}

void MemoryChunkHeader::SetYoungGenerationPageFlags(MarkingMode marking_mode) {
  SetFlag(MemoryChunkHeader::POINTERS_TO_HERE_ARE_INTERESTING);
  if (marking_mode != MarkingMode::kNoMarking) {
    SetFlag(MemoryChunkHeader::POINTERS_FROM_HERE_ARE_INTERESTING);
    SetFlag(MemoryChunkHeader::INCREMENTAL_MARKING);
  } else {
    ClearFlag(MemoryChunkHeader::POINTERS_FROM_HERE_ARE_INTERESTING);
    ClearFlag(MemoryChunkHeader::INCREMENTAL_MARKING);
  }
}

}  // namespace internal
}  // namespace v8
