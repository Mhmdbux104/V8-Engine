// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/base/active-system-pages.h"

#include "src/base/bits.h"
#include "src/base/macros.h"

namespace v8 {
namespace internal {

size_t ActiveSystemPages::Add(uintptr_t start, uintptr_t end,
                              size_t page_size_bits) {
  size_t page_size = 1 << page_size_bits;

  DCHECK_LT(start, end);
  DCHECK_LE(end, kMaxPages * (1 << page_size_bits));

  // Make sure we don't get the full page size as argument.
  DCHECK_LT(page_size_bits, sizeof(uintptr_t) * CHAR_BIT);

  uintptr_t start_page = RoundDown(start, page_size) >> page_size_bits;
  uintptr_t end_page = RoundUp(end, page_size) >> page_size_bits;
  DCHECK_LT(start_page, end_page);

  uintptr_t bits = end_page - start_page;
  DCHECK_LE(bits, kMaxPages);
  bitset_t mask = bits == kMaxPages
                      ? static_cast<int64_t>(-1)
                      : ((static_cast<uint64_t>(1) << bits) - 1) << start_page;
  bitset_t added_pages = ~value_ & mask;
  value_ |= mask;
  return added_pages.count();
}

size_t ActiveSystemPages::Reduce(ActiveSystemPages updated_value) {
  DCHECK_EQ(~value_ & updated_value.value_, 0);
  bitset_t removed_pages(value_ & ~updated_value.value_);
  value_ = updated_value.value_;
  return removed_pages.count();
}

size_t ActiveSystemPages::Clear() {
  size_t removed_pages = value_.count();
  value_ = 0;
  return removed_pages;
}

size_t ActiveSystemPages::Size(size_t page_size) {
  DCHECK(base::bits::IsPowerOfTwo(page_size));
  return value_.count() * page_size;
}

}  // namespace internal
}  // namespace v8
