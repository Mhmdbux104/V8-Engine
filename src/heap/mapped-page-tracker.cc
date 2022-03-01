// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/mapped-page-tracker.h"

#include <cstdint>

#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/heap/memory-allocator.h"
#include "src/heap/memory-chunk-inl.h"
#include "src/heap/paged-spaces.h"

namespace v8 {
namespace internal {

size_t MappedPageBitSet::AddPages(uintptr_t start, uintptr_t end) {
  DCHECK_LT(start, end);
  DCHECK_LE(end, kMinPageSize * kMaxPages);

  uintptr_t start_page = RoundDown(start, kMinPageSize) >> kMinPageSizeBits;
  uintptr_t end_page = RoundUp(end, kMinPageSize) >> kMinPageSizeBits;

  uintptr_t bits = end_page - start_page;
  bitset mask = ((static_cast<uint64_t>(1) << bits) - 1) << start_page;
  bitset added_pages = ~value_ & mask;
  value_ |= mask;
  return added_pages.count();
}

size_t MappedPageBitSet::ReducePages(MappedPageBitSet updated_value) {
  DCHECK_EQ(~value_ & updated_value.value_, 0);
  bitset removed_pages(value_ & ~updated_value.value_);
  value_ = updated_value.value_;
  return removed_pages.count();
}

size_t MappedPageBitSet::ClearPages() {
  size_t removed_pages = value_.count();
  value_ = 0;
  return removed_pages;
}

}  // namespace internal
}  // namespace v8
