// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/microtask-queue.h"

#include "src/objects/microtask-queue-inl.h"

namespace v8 {
namespace internal {

// DCHECK requires this for taking the reference of it.
constexpr int MicrotaskQueue::kInlineQueueCapacity;

// static
void MicrotaskQueue::EnqueueMicrotask(Isolate* isolate,
                                      Handle<MicrotaskQueue> microtask_queue,
                                      Handle<Microtask> microtask) {
  int num_tasks = microtask_queue->pending_microtask_count();
  if (num_tasks < kInlineQueueCapacity) {
    // Append to the inline ring buffer.
    DCHECK_EQ(0, microtask_queue->queue()->length());
    DCHECK(
        microtask_queue->inline_buffer_item(num_tasks)->IsUndefined(isolate));
    microtask_queue->set_inline_buffer_item(num_tasks, *microtask);
    microtask_queue->set_pending_microtask_count(num_tasks + 1);
    return;
  }

  Handle<FixedArray> queue;
  if (num_tasks == kInlineQueueCapacity) {
    // Promote the inline ring buffer to the out-of-line queue.
    DCHECK_EQ(0, microtask_queue->queue()->length());

    // Copy the existing contents of the inline ring buffer to the newly
    // allocated FixedArray.
    queue = isolate->factory()->NewFixedArray(2 * kInlineQueueCapacity);
    for (int i = 0; i < kInlineQueueCapacity; ++i) {
      queue->set(i, microtask_queue->inline_buffer_item(i));

      // Fill the inline ring buffer with the undefined value.
      microtask_queue->set_inline_buffer_item(
          i, *isolate->factory()->undefined_value());
    }
    microtask_queue->set_queue(*queue);
  } else {
    queue = Handle<FixedArray>(microtask_queue->queue(), isolate);
    DCHECK_LE(num_tasks, queue->length());
    if (num_tasks == queue->length()) {
      queue = isolate->factory()->CopyFixedArrayAndGrow(
          queue, std::max(num_tasks, kInlineQueueCapacity));
      microtask_queue->set_queue(*queue);
    }
  }

  DCHECK_LE(2 * kInlineQueueCapacity, queue->length());
  DCHECK_LT(num_tasks, queue->length());
  DCHECK(queue->get(num_tasks)->IsUndefined(isolate));
  queue->set(num_tasks, *microtask);
  microtask_queue->set_pending_microtask_count(num_tasks + 1);
}

// static
void MicrotaskQueue::RunMicrotasks(Handle<MicrotaskQueue> microtask_queue) {
  UNIMPLEMENTED();
}

}  // namespace internal
}  // namespace v8
