// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/zone/accounting-allocator.h"

#include <memory>

#include "src/base/bounded-page-allocator.h"
#include "src/base/logging.h"
#include "src/base/macros.h"
#include "src/execution/isolate.h"
#include "src/heap/page-pool.h"
#include "src/utils/allocation.h"
#include "src/zone/zone-compression.h"
#include "src/zone/zone-segment.h"

namespace v8 {
namespace internal {

// These definitions are here in order to please the linker, which in debug mode
// sometimes requires static constants to be defined in .cc files.
const size_t ZoneCompression::kReservationSize;
const size_t ZoneCompression::kReservationAlignment;

namespace {

static constexpr size_t kMinZonePageSize = 128 * KB;
static constexpr size_t kMinZonePageAlignment = 16 * KB;

std::optional<VirtualMemory> GetOrCreateMemoryForSegment(Isolate* isolate,
                                                         size_t bytes) {
  DCHECK_EQ(0, bytes % kMinZonePageSize);
  if (isolate && bytes == kMinZonePageSize) {
    auto maybe_reservation =
        IsolateGroup::current()->page_pool()->RemoveZoneReservation(isolate);
    if (maybe_reservation) {
      return maybe_reservation;
    }
  }

  v8::PageAllocator* platform_page_allocator = GetPlatformPageAllocator();
  VirtualMemory memory(platform_page_allocator, bytes, nullptr,
                       kMinZonePageAlignment, v8::PageAllocator::kReadWrite);
  if (V8_UNLIKELY(!memory.IsReserved())) {
    return std::nullopt;
  }
  CHECK(IsAligned(memory.address(), kMinZonePageAlignment));
  return memory;
}

}  // namespace

AccountingAllocator::AccountingAllocator() = default;

AccountingAllocator::AccountingAllocator(Isolate* isolate)
    : isolate_(isolate) {}

AccountingAllocator::~AccountingAllocator() = default;

Segment* AccountingAllocator::AllocateSegment(size_t bytes,
                                              bool supports_compression) {
  void* memory = nullptr;
  if (isolate_) {
    // Arbitrary maximum for individual segments to avoid an overflow in
    // `RoundUp()` below.
    static constexpr size_t kMaxSize = size_t{2} * GB;
    if (bytes >= kMaxSize) {
      return nullptr;
    }
    bytes = RoundUp(bytes, kMinZonePageSize);
    std::optional<VirtualMemory> maybe_reservation =
        GetOrCreateMemoryForSegment(isolate_, bytes);
    if (V8_UNLIKELY(!maybe_reservation)) {
      return nullptr;
    }
    VirtualMemory reservation = std::move(maybe_reservation.value());
    CHECK(reservation.IsReserved());
    DCHECK_GE(reservation.size(), bytes);
    memory = reinterpret_cast<void*>(reservation.address());
    reservation.Reset();
  } else {
    auto result = AllocAtLeastWithRetry(bytes);
    memory = result.ptr;
    bytes = result.count;
    if (!memory) {
      return nullptr;
    }
  }

  size_t current =
      current_memory_usage_.fetch_add(bytes, std::memory_order_relaxed) + bytes;
  size_t max = max_memory_usage_.load(std::memory_order_relaxed);
  while (current > max && !max_memory_usage_.compare_exchange_weak(
                              max, current, std::memory_order_relaxed)) {
    // {max} was updated by {compare_exchange_weak}; retry.
  }
  DCHECK_LE(sizeof(Segment), bytes);
  Segment* segment = new (reinterpret_cast<void*>(memory)) Segment(bytes);
  return segment;
}

void AccountingAllocator::ReturnSegment(Segment* segment,
                                        bool supports_compression) {
  segment->ZapContents();
  size_t segment_size = segment->total_size();
  current_memory_usage_.fetch_sub(segment_size, std::memory_order_relaxed);
  segment->ZapHeader();
  if (isolate_) {
    VirtualMemory reservation(GetPlatformPageAllocator(),
                              reinterpret_cast<Address>(segment), segment_size);
    if (reservation.size() == kMinZonePageSize) {
      IsolateGroup::current()->page_pool()->AddZoneReservation(
          isolate_, std::move(reservation));
    }
  } else {
    free(segment);
  }
}

}  // namespace internal
}  // namespace v8
