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
constexpr MemoryChunkHeader::MainThreadFlags MemoryChunkHeader::kAllFlagsMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kPointersToHereAreInterestingMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kPointersFromHereAreInterestingMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kEvacuationCandidateMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kIsInYoungGenerationMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kIsLargePageMask;
// static
constexpr MemoryChunkHeader::MainThreadFlags
    MemoryChunkHeader::kSkipEvacuationSlotsRecordingMask;

BasicMemoryChunk::BasicMemoryChunk(Heap* heap, BaseSpace* space,
                                   size_t chunk_size, Address area_start,
                                   Address area_end, VirtualMemory reservation)
    : header_(MemoryChunkHeader::FromAddress(area_start)),
      size_(chunk_size),
      heap_(heap),
      isolate_(heap->isolate()),
      area_start_(area_start),
      area_end_(area_end),
      allocated_bytes_(area_end - area_start),
      high_water_mark_(area_start - address()),
      owner_(space),
      reservation_(std::move(reservation)) {}

bool BasicMemoryChunk::InOldSpace() const {
  return owner()->identity() == OLD_SPACE;
}

bool BasicMemoryChunk::InLargeObjectSpace() const {
  return owner()->identity() == LO_SPACE;
}

#ifdef THREAD_SANITIZER
void BasicMemoryChunk::SynchronizedHeapLoad() const {
  CHECK(reinterpret_cast<Heap*>(
            base::Acquire_Load(reinterpret_cast<base::AtomicWord*>(
                &(const_cast<BasicMemoryChunk*>(this)->heap_)))) != nullptr ||
        GetHeader()->IsFlagSet(MemoryChunkHeader::READ_ONLY_HEAP));
}
#endif

class BasicMemoryChunkValidator {
  // Computed offsets should match the compiler generated ones.
  static_assert(MemoryChunkLayout::kFlagsOffset ==
                offsetof(MemoryChunkHeader, main_thread_flags_));
  static_assert(MemoryChunkLayout::kChunkOffset ==
                offsetof(MemoryChunkHeader, chunk_));
  static_assert(MemoryChunkLayout::kSizeOffset ==
                offsetof(BasicMemoryChunk, size_));
  static_assert(MemoryChunkLayout::kHeapOffset ==
                offsetof(BasicMemoryChunk, heap_));
  static_assert(offsetof(BasicMemoryChunk, size_) ==
                MemoryChunkLayout::kSizeOffset);
  static_assert(offsetof(BasicMemoryChunk, heap_) ==
                MemoryChunkLayout::kHeapOffset);
  static_assert(offsetof(BasicMemoryChunk, area_start_) ==
                MemoryChunkLayout::kAreaStartOffset);
  static_assert(offsetof(BasicMemoryChunk, area_end_) ==
                MemoryChunkLayout::kAreaEndOffset);
  static_assert(offsetof(BasicMemoryChunk, allocated_bytes_) ==
                MemoryChunkLayout::kAllocatedBytesOffset);
  static_assert(offsetof(BasicMemoryChunk, wasted_memory_) ==
                MemoryChunkLayout::kWastedMemoryOffset);
  static_assert(offsetof(BasicMemoryChunk, high_water_mark_) ==
                MemoryChunkLayout::kHighWaterMarkOffset);
  static_assert(offsetof(BasicMemoryChunk, owner_) ==
                MemoryChunkLayout::kOwnerOffset);
  static_assert(offsetof(BasicMemoryChunk, reservation_) ==
                MemoryChunkLayout::kReservationOffset);
};

}  // namespace internal
}  // namespace v8
