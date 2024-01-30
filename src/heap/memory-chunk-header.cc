// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/memory-chunk-header.h"

#include "src/heap/base-space.h"
#include "src/heap/basic-memory-chunk.h"
#include "src/heap/large-page.h"
#include "src/heap/memory-chunk.h"
#include "src/heap/read-only-spaces.h"

namespace v8 {
namespace internal {

void MemoryChunkHeader::TmpUninitialize() {
  CHECK(chunk_ != nullptr);
  delete chunk_;
  // chunk_ = nullptr;
}

MemoryChunkHeader::MemoryChunkHeader(ReadOnlyPage* chunk)
    : chunk_(new BasicMemoryChunk*(chunk)) {
  SetFlags(MemoryChunkHeader::NEVER_EVACUATE |
           MemoryChunkHeader::READ_ONLY_HEAP);
}

MemoryChunkHeader::MemoryChunkHeader(class MemoryChunk* chunk,
                                     Executability executable)
    : chunk_(new BasicMemoryChunk*(chunk)) {
  if (executable == EXECUTABLE) {
    SetFlag(MemoryChunkHeader::IS_EXECUTABLE);
    // Executable chunks are also trusted as they contain machine code and live
    // outside the sandbox (when it is enabled). While mostly symbolic, this is
    // needed for two reasons:
    // 1. We have the invariant that IsTrustedObject(obj) implies
    //    IsTrustedSpaceObject(obj), where IsTrustedSpaceObject checks the
    //    IS_TRUSTED flag on the host chunk. As InstructionStream objects are
    //    trusted, their host chunks must also be marked as such.
    // 2. References between trusted objects must use the TRUSTED_TO_TRUSTED
    //    remembered set. However, that will only be used if both the host
    //    and the value chunk are marked as IS_TRUSTED.
    SetFlag(MemoryChunkHeader::IS_TRUSTED);
  }

  // All pages of a shared heap need to be marked with this flag.
  if (chunk->InSharedSpace()) {
    SetFlag(MemoryChunkHeader::IN_WRITABLE_SHARED_SPACE);
  }

  // All pages belonging to a trusted space need to be marked with this flag.
  if (chunk->InTrustedSpace()) {
    SetFlag(MemoryChunkHeader::IS_TRUSTED);
  }
}

MemoryChunkHeader::MemoryChunkHeader(LargePage* chunk, Executability executable)
    : MemoryChunkHeader(reinterpret_cast<class MemoryChunk*>(chunk),
                        executable) {
  SetFlag(MemoryChunkHeader::LARGE_PAGE);
}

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
