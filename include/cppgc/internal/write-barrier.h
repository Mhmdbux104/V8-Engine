// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_WRITE_BARRIER_H_
#define INCLUDE_CPPGC_INTERNAL_WRITE_BARRIER_H_

#include "cppgc/internal/api-constants.h"
#include "cppgc/internal/process-heap.h"
#include "v8config.h"  // NOLINT(build/include_directory)

#if defined(CPPGC_YOUNG_GENERATION)
#include "cppgc/internal/caged-heap-local-data.h"
#endif

namespace cppgc {
namespace internal {

class BasePage;
class Heap;

class V8_EXPORT WriteBarrier final {
 public:
  static V8_INLINE void MarkingBarrier(const void* slot, const void* value) {
#if defined(CPPGC_YOUNG_GENERATION)
    const uintptr_t start =
        reinterpret_cast<uintptr_t>(value) &
        ~(api_constants::kCagedHeapReservationAlignment - 1);
    const uintptr_t slot_offset = reinterpret_cast<uintptr_t>(slot) - start;
    if (slot_offset > api_constants::kCagedHeapReservationSize) {
      // Check if slot is on stack or value is sentinel or nullptr.
      return;
    }

    CagedHeapLocalData* local_data =
        reinterpret_cast<CagedHeapLocalData*>(start);
    if (V8_UNLIKELY(local_data->is_marking_in_progress)) {
      MarkingBarrierSlow(slot, value);
    } else {
      GenerationalBarrier(local_data, slot, slot_offset,
                          reinterpret_cast<uintptr_t>(value) - start);
    }
#else
    if (V8_LIKELY(!ProcessHeap::IsAnyIncrementalOrConcurrentMarking())) return;

    MarkingBarrierSlow(slot, value);
#endif
  }

 private:
  WriteBarrier() = delete;

#if defined(CPPGC_YOUNG_GENERATION)
  static V8_INLINE void GenerationalBarrier(CagedHeapLocalData* local_data,
                                            const void* slot,
                                            uintptr_t slot_offset,
                                            uintptr_t value_offset) {
    const FilterTable& filter_table = local_data->filter_table;

    // Bail out if the slot is in young generation.
    if (V8_LIKELY(filter_table.IsYoung(slot_offset))) return;

    // Since filter table is a probabilistic data structure, we can't reliably
    // check if the value is old.

    // Record slot.
    local_data->remembered_slots.insert(const_cast<void*>(slot));
  }
#endif

  static void MarkingBarrierSlow(const void* slot, const void* value);
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_WRITE_BARRIER_H_
