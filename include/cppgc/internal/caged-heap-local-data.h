// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_
#define INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_

#if !defined(CPPGC_YOUNG_GENERATION)
#error "Must be compiled with young generation enabled"
#endif

#include <array>
#include <set>

#include "cppgc/internal/api-constants.h"
#include "cppgc/internal/logging.h"
#include "cppgc/platform.h"

namespace cppgc {
namespace internal {

// FilterTable contains entries that correspond to 4KB memory regions. If an
// entry is marked as 'young', it's guaranteed to contain *only* young objects.
// The table may contain false negatives.
class FilterTable final {
  static constexpr size_t kFilterGranularityBits = 12;  // 4KiB per byte.

 public:
  static constexpr size_t kEntrySizeInBytes = 1 << kFilterGranularityBits;

  bool IsYoung(uintptr_t offset) const { return table_[entry(offset)]; }
  void SetYoung(uintptr_t offset) { table_[entry(offset)] = true; }

  void Reset(PageAllocator* allocator);

 private:
  static constexpr size_t kFilterTableSize =
      api_constants::kCagedHeapReservationSize >> kFilterGranularityBits;

  size_t entry(uintptr_t offset) const {
    const size_t entry = offset >> kFilterGranularityBits;
    CPPGC_DCHECK(table_.size() > entry);
    return entry;
  }

  std::array<bool, kFilterTableSize> table_;
};

struct CagedHeapLocalData final {
  bool is_marking_in_progress = false;
  std::set<void*> remembered_slots;
  FilterTable filter_table;
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_CAGED_HEAP_LOCAL_DATA_H_
