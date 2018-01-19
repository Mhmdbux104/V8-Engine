// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MICROTASK_QUEUE_INL_H_
#define V8_OBJECTS_MICROTASK_QUEUE_INL_H_

#include "src/heap/heap.h"
#include "src/heap/incremental-marking.h"
#include "src/objects/microtask-queue.h"

#include "v8/src/objects/object-macros.h"

namespace v8 {
namespace internal {

CAST_ACCESSOR(MicrotaskQueue);

ACCESSORS(MicrotaskQueue, queue, FixedArray, kQueueOffset)
INT_ACCESSORS(MicrotaskQueue, pending_microtask_count,
              kPendingMicrotaskCountOffset)
INT_ACCESSORS(MicrotaskQueue, bailout_index, kBailoutIndexOffset)
INT_ACCESSORS(MicrotaskQueue, bailout_count, kBailoutCountOffset)
INT_ACCESSORS(MicrotaskQueue, microtask_scope_depth,
              kMicrotaskScopeDepthOffset);
SMI_ACCESSORS(MicrotaskQueue, bit_field, kBitFieldOffset)
ACCESSORS(MicrotaskQueue, completed_callbacks, FixedArray,
          kCompletedCallbacksOffset)

BOOL_ACCESSORS(MicrotaskQueue, bit_field, is_running, kIsRunningBit)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_H_
