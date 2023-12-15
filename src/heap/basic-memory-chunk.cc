// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/basic-memory-chunk.h"

#include <cstdlib>

#include "src/heap/heap-write-barrier-inl.h"
#include "src/heap/incremental-marking.h"
#include "src/heap/marking-inl.h"
#include "src/objects/heap-object.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

// static
constexpr BasicMemoryChunk::MainThreadFlags MemoryChunkHeader::kAllFlagsMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags
    MemoryChunkHeader::kPointersToHereAreInterestingMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags
    MemoryChunkHeader::kPointersFromHereAreInterestingMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags
    MemoryChunkHeader::kEvacuationCandidateMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags
    MemoryChunkHeader::kIsInYoungGenerationMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags MemoryChunkHeader::kIsLargePageMask;
// static
constexpr BasicMemoryChunk::MainThreadFlags
    MemoryChunkHeader::kSkipEvacuationSlotsRecordingMask;

BasicMemoryChunk::BasicMemoryChunk(Heap* heap, BaseSpace* space,
                                   size_t chunk_size, Address area_start,
                                   Address area_end, VirtualMemory reservation)
    : MemoryChunkHeader(heap),
      size_(chunk_size),
      area_start_(area_start),
      area_end_(area_end),
      allocated_bytes_(area_end - area_start),
      high_water_mark_(area_start - reinterpret_cast<Address>(this)),
      owner_(space),
      reservation_(std::move(reservation)) {}

bool BasicMemoryChunk::InOldSpace() const {
  return owner()->identity() == OLD_SPACE;
}

bool BasicMemoryChunk::InLargeObjectSpace() const {
  return owner()->identity() == LO_SPACE;
}

bool BasicMemoryChunk::IsTrusted() const {
  bool is_trusted = IsFlagSet(IS_TRUSTED);
  DCHECK_EQ(is_trusted, owner()->identity() == TRUSTED_SPACE ||
                            owner()->identity() == TRUSTED_LO_SPACE);
  return is_trusted;
}

#ifdef THREAD_SANITIZER
void BasicMemoryChunk::SynchronizedHeapLoad() const {
  CHECK(reinterpret_cast<Heap*>(
            base::Acquire_Load(reinterpret_cast<base::AtomicWord*>(
                &(const_cast<BasicMemoryChunk*>(this)->heap_)))) != nullptr ||
        IsFlagSet(READ_ONLY_HEAP));
}
#endif

}  // namespace internal
}  // namespace v8
