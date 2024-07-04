// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/leaptiering-table.h"

#include "src/common/code-memory-access-inl.h"
#include "src/execution/isolate.h"
#include "src/logging/counters.h"
#include "src/sandbox/leaptiering-table-inl.h"

#ifdef V8_ENABLE_SANDBOX

namespace v8 {
namespace internal {

uint32_t LeaptieringTable::Sweep(Space* space, Counters* counters) {
  uint32_t num_live_entries = GenericSweep(space);
  counters->leaptiering_entries_count()->AddSample(num_live_entries);
  return num_live_entries;
}

void LeaptieringTable::Initialize() {
  ExternalEntityTable<LeaptieringEntry,
                      kLeaptieringTableReservationSize>::Initialize();
  CHECK(ThreadIsolation::WriteProtectMemory(
      base(), kLeaptieringTableReservationSize,
      PageAllocator::Permission::kNoAccess));
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(LeaptieringTable,
                                GetProcessWideLeaptieringTable)

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_SANDBOX
