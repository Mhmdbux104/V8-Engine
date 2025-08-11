// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/globals.h"
#include "src/handles/handles.h"
#include "src/objects/objects.h"
#include "test/unittests/test-utils.h"

namespace v8::internal {

using HeapWriteBarrierTest = TestWithIsolate;

#if ENABLE_SLOW_DCHECKS

TEST_F(HeapWriteBarrierTest, NoSkipWriteBarrierOnOldObject) {
  HandleScope scope(isolate());
  DirectHandle<HeapNumber> number = i_isolate()->factory()->NewHeapNumber(10.0);
  DirectHandle<FixedArray> latest =
      i_isolate()->factory()->NewFixedArray(1, AllocationType::kOld);
  EXPECT_DEATH({ latest->set(0, *number, SKIP_WRITE_BARRIER); }, "");
}

TEST_F(HeapWriteBarrierTest, NoSkipWriteBarrierOnPreviousYoungAllocation) {
  HandleScope scope(isolate());
  DirectHandle<HeapNumber> number = i_isolate()->factory()->NewHeapNumber(10.0);
  DirectHandle<FixedArray> previous =
      i_isolate()->factory()->NewFixedArray(1, AllocationType::kYoung);
  // TODO(437096305): Remove once we do not allow-list all allocations in the
  // current LAB anymore.
  i_isolate()
      ->main_thread_local_heap()
      ->allocator()
      ->FreeLinearAllocationAreas();
  DirectHandle<FixedArray> latest =
      i_isolate()->factory()->NewFixedArray(1, AllocationType::kYoung);
  latest->set(0, *number, SKIP_WRITE_BARRIER);
  EXPECT_DEATH({ previous->set(0, *number, SKIP_WRITE_BARRIER); }, "");
}

TEST_F(HeapWriteBarrierTest,
       NoSkipWriteBarrierOnYoungAllocationAfterSafepoint) {
  HandleScope scope(isolate());
  DirectHandle<HeapNumber> number = i_isolate()->factory()->NewHeapNumber(10.0);
  DirectHandle<FixedArray> latest =
      i_isolate()->factory()->NewFixedArray(1, AllocationType::kYoung);
  // TODO(437096305): Remove once we do not allow-list all allocations in the
  // current LAB anymore.
  i_isolate()
      ->main_thread_local_heap()
      ->allocator()
      ->FreeLinearAllocationAreas();
  i_isolate()->main_thread_local_heap()->Safepoint();
  EXPECT_DEATH({ latest->set(0, *number, SKIP_WRITE_BARRIER); }, "");
}

#endif  // V8_ENABLE_WRITE_BARRIER_VERIFICATION

}  // namespace v8::internal
