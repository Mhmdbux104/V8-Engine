// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_
#define INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_

#if !defined(CPPGC_YOUNG_GENERATION)
#error "Must be compiled with young generation enabled"
#endif

#include <algorithm>
#include <array>
#include <set>

#include "include/cppgc/internal/api-constants.h"
#include "include/cppgc/internal/logging.h"

namespace cppgc {
namespace internal {

class FilterTable final {
 public:
  bool IsYoung(uintptr_t offset) const { return entry(offset); }
  void SetYoung(uintptr_t offset) { table_[entry(offset)] = true; }

  void Clear() { std::fill(table_.begin(), table_.end(), false); }

 private:
  static constexpr size_t kFilterGranularityBits = 12;  // 4KiB per byte.
  static constexpr size_t kFilterTableSize =
      api_constants::kCagedHeapReservationSize >> kFilterGranularityBits;

  size_t entry(uintptr_t offset) const {
    const size_t entry = offset >> kFilterGranularityBits;
    CPPGC_DCHECK(table_.size() > entry);
    return entry;
  }

  // TODO(chromium:1029379): Implement lazy table committing.
  std::array<bool, kFilterTableSize> table_;
};

struct CagedHeapLocalData final {
  bool is_marking_in_progress = false;
  FilterTable filter_table;
  std::set<void*> remembered_slots;
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_
