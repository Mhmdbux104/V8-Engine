// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/microtask-queue.h"

#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

void NoopCallback(void*) {}

class MicrotaskQueueTest : public ::v8::internal::TestWithIsolate {
 public:
  Handle<Microtask> NewMicrotask() {
    MicrotaskCallback callback = &NoopCallback;
    void* data = nullptr;
    return factory()->NewCallbackTask(
        factory()->NewForeign(reinterpret_cast<Address>(callback)),
        factory()->NewForeign(reinterpret_cast<Address>(data)));
  }
};

TEST_F(MicrotaskQueueTest, EnqueueMicrotask) {
  Handle<MicrotaskQueue> microtask_queue = factory()->NewMicrotaskQueue();
  Handle<Microtask> microtask = NewMicrotask();

  EXPECT_EQ(0, microtask_queue->pending_microtask_count());
  MicrotaskQueue::EnqueueMicrotask(isolate(), microtask_queue, microtask);
  EXPECT_EQ(1, microtask_queue->pending_microtask_count());
  ASSERT_LE(1, microtask_queue->queue()->length());
  EXPECT_EQ(*microtask, microtask_queue->queue()->get(0));
}

}  // namespace internal
}  // namespace v8
