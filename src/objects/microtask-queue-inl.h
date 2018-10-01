// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MICROTASK_QUEUE_INL_H_
#define V8_OBJECTS_MICROTASK_QUEUE_INL_H_

#include "src/objects/microtask-queue.h"

#include "src/objects-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

CAST_ACCESSOR(MicrotaskQueue)
SMI_ACCESSORS(MicrotaskQueue, pending_microtask_count,
              kPendingMicrotaskCountOffset)
SMI_ACCESSORS(MicrotaskQueue, inline_queue_head, kInlineQueueHeadOffset)
ACCESSORS(MicrotaskQueue, queue, FixedArray, kQueueOffset)

int MicrotaskQueue::inline_buffer_offset(int index) const {
  DCHECK_LE(0, index);
  DCHECK_LT(index, kInlineQueueCapacity);
  int inline_buffer_index =
      (inline_queue_head() + index) % kInlineQueueCapacity;
  return kInlineBufferOffset + inline_buffer_index * kPointerSize;
}

Object* MicrotaskQueue::inline_buffer_item(int index) const {
  Object* value = Object::cast(READ_FIELD(this, inline_buffer_offset(index)));
  return value;
}

void MicrotaskQueue::set_inline_buffer_item(int index, Object* value,
                                            WriteBarrierMode mode) {
  int offset = inline_buffer_offset(index);
  WRITE_FIELD(this, offset, value);
  CONDITIONAL_WRITE_BARRIER(this, offset, value, mode);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_QUEUE_INL_H_
