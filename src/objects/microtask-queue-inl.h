// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MICROTASK_QUEUE_INL_H_
#define V8_OBJECTS_MICROTASK_QUEUE_INL_H_

#include "src/objects/microtask-queue.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

CAST_ACCESSOR(MicrotaskQueue)

SMI_ACCESSORS(MicrotaskQueue, bit_field, kBitFieldOffset);
SMI_ACCESSORS(MicrotaskQueue, pending_microtask_count,
              kPendingMicrotaskCountOffset);
ACCESSORS(MicrotaskQueue, pending_microtasks, FixedArray,
          kPendingMicrotasksOffset);
ACCESSORS(MicrotaskQueue, microtasks_completed_callbacks, FixedArray,
          kMicrotasksCompletedCallbacksOffset);

SMI_ACCESSORS(MicrotaskQueue, microtask_scope_depth,
              kMicrotaskScopeDepthOffset);
BIT_FIELD_ACCESSORS(MicrotaskQueue, bit_field, is_running,
                    MicrotaskQueue::IsRunningBit);

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_INL_H_
