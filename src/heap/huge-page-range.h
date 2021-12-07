// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_HUGE_PAGE_RANGE_H_
#define V8_HEAP_HUGE_PAGE_RANGE_H_

#include "src/base/build_config.h"
#include "src/heap/spaces.h"

namespace v8 {
namespace internal {
class HugePageRange {
 public:
  class PageIterator {
   public:
    PageIterator(const PageIterator& rhs) V8_NOEXCEPT {
      huge_page_range_ = rhs.huge_page_range_;
      index_ = rhs.index_;
    }

    Page* operator*() {
      if (index_ >= HugePageRange::kMaxPageNum) {
        return nullptr;
      }
      Address page_base =
          huge_page_range_->address() + index_ * Page::kPageSize;
      Page* page = Page::FromAddress(page_base);
      return page;
    }

    void operator++() { index_++; }

    bool operator!=(const PageIterator& rhs) {
      return (huge_page_range_ != rhs.huge_page_range_) ||
             (index_ != rhs.index_);
    }

   private:
    explicit PageIterator(HugePageRange* huge_page_range, uint32_t index)
        : huge_page_range_(huge_page_range), index_(index) {}

    HugePageRange* huge_page_range_;
    uint32_t index_;
    friend HugePageRange;
  };

  static const size_t kHugeRangeSize = 1U << kHugePageSizeBits;

  static const size_t kMaxPageNum = kHugeRangeSize / Page::kPageSize;

  static HugePageRange* Initialize(Heap* heap, BaseSpace* owner,
                                   VirtualMemory reservation);

  static void InitializePooled(HugePageRange* range, Heap* heap,
                               BaseSpace* owner);

  static const intptr_t kAlignment =
      (static_cast<uintptr_t>(1) << kHugePageSizeBits);

  static const intptr_t kAlignmentMask = kAlignment - 1;

  static Address BaseAddress(Address a) { return a & ~kAlignmentMask; }

  static HugePageRange* FromAddress(Address a);

  size_t page_num() { return page_num_; }

  void PageNumIncrease() { page_num_++; }

  VirtualMemory* reserved_memory() { return &reserved_; }

  Address address() { return reserved_.address(); }

  void SetPreFreed() { pre_freed_ = true; }

  bool pre_freed() { return pre_freed_; }

  void SetPooled() { pooled_ = true; }

  bool pooled() { return pooled_; }

  void set_owner(BaseSpace* space) { owner_ = space; }

  void Reset();

  Heap* heap() { return heap_; }

  PageIterator begin() { return PageIterator(this, 0); }

  PageIterator end() { return PageIterator(this, HugePageRange::kMaxPageNum); }

 protected:
  size_t page_num_ = 0;
  VirtualMemory reserved_;
  BaseSpace* owner_;
  Heap* heap_;

  bool pre_freed_ = false;
  bool pooled_ = false;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_HUGE_PAGE_RANGE_H_
