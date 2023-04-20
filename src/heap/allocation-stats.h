// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_ALLOCATION_STATS_H_
#define V8_HEAP_ALLOCATION_STATS_H_

#include <atomic>
#include <unordered_map>

#include "src/base/macros.h"
#include "src/heap/basic-memory-chunk.h"

namespace v8 {
namespace internal {

// An abstraction of the accounting statistics of a page-structured space.
//
// The stats are only set by functions that ensure they stay balanced. These
// functions increase or decrease one of the non-capacity stats in conjunction
// with capacity, or else they always balance increases and decreases to the
// non-capacity stats.
class AllocationStats final {
 public:
  AllocationStats() = default;

  AllocationStats(const AllocationStats&) = delete;  // Unused.
  AllocationStats& operator=(const AllocationStats& other) V8_NOEXCEPT {
    capacity_ = other.capacity_.load();
    size_.store(other.size_);
#ifdef DEBUG
    allocated_on_page_ = other.allocated_on_page_;
#endif
    return *this;
  }

  void Reset() {
    capacity_ = 0;
    ResetSize();
  }

  void ResetSize() {
    size_ = 0;
#ifdef DEBUG
    allocated_on_page_.clear();
#endif
  }

  size_t Capacity() const { return capacity_.load(std::memory_order_relaxed); }
  size_t Size() const { return size_.load(std::memory_order_relaxed); }
#ifdef DEBUG
  size_t AllocatedOnPage(const BasicMemoryChunk* page) const {
    return allocated_on_page_.at(page);
  }
#endif

  void IncreaseAllocatedBytes(size_t bytes, const BasicMemoryChunk* page) {
    DCHECK_IMPLIES(V8_COMPRESS_POINTERS_8GB_BOOL,
                   IsAligned(bytes, kObjectAlignment8GbHeap));
#ifdef DEBUG
    size_t size = size_;
    DCHECK_GE(size + bytes, size);
#endif
    size_.fetch_add(bytes, std::memory_order_relaxed);
#ifdef DEBUG
    allocated_on_page_[page] += bytes;
#endif
  }

  void DecreaseAllocatedBytes(size_t bytes, const BasicMemoryChunk* page) {
    DCHECK_GE(size_, bytes);
    size_.fetch_sub(bytes, std::memory_order_relaxed);
#ifdef DEBUG
    DCHECK_GE(allocated_on_page_[page], bytes);
    allocated_on_page_[page] -= bytes;
#endif
  }

  void DecreaseCapacity(size_t bytes) {
    DCHECK_GE(capacity_, bytes);
    DCHECK_GE(capacity_ - bytes, size_);
    capacity_.fetch_sub(bytes, std::memory_order_relaxed);
  }

  void IncreaseCapacity(size_t bytes) {
    DCHECK_GE(capacity_ + bytes, capacity_);
    capacity_.fetch_add(bytes, std::memory_order_relaxed);
  }

 private:
  // The number of payload bytes (i.e., not including page bookkeeping
  // structures) currently in the space.
  //
  // May be accessed from multiple threads (during evacuation or for checking
  // capacity against incremental marking starting limits).
  std::atomic<size_t> capacity_{0};

  // The number of allocated bytes.
  std::atomic<size_t> size_{0};

#ifdef DEBUG
  std::unordered_map<const BasicMemoryChunk*, size_t, BasicMemoryChunk::Hasher>
      allocated_on_page_;
#endif
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_ALLOCATION_STATS_H_
