// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/microtask-queue.h"

#include "src/api.h"
#include "src/heap/heap-inl.h"
#include "src/isolate.h"
#include "src/objects/fixed-array.h"
#include "src/objects/microtask-inl.h"
#include "src/roots-inl.h"

namespace v8 {
namespace internal {

void MicrotaskQueue::EnqueueMicrotask(Isolate* isolate,
                                      Handle<Microtask> microtask) {
  Handle<FixedArray> queue(pending_microtasks(), isolate);
  int num_tasks = pending_microtask_count();
  DCHECK_LE(num_tasks, queue->length());
  if (num_tasks == queue->length()) {
    queue = isolate->factory()->CopyFixedArrayAndGrow(queue,
                                                      std::max(num_tasks, 8));
    set_pending_microtasks(*queue);
  }
  DCHECK_LE(8, queue->length());
  DCHECK_LT(num_tasks, queue->length());
  DCHECK(queue->get(num_tasks)->IsUndefined(isolate));
  queue->set(num_tasks, *microtask);
  set_pending_microtask_count(num_tasks + 1);
}

void MicrotaskQueue::RunMicrotasks(Isolate* isolate) {
  // Increase call depth to prevent recursive callbacks.
  // v8::Isolate::SuppressMicrotaskExecutionScope suppress(
  //     this, reinterpret_cast<v8::Isolate*>(isolate));

  if (pending_microtask_count()) {
    set_is_running(true);
    // TRACE_EVENT0("v8.execute", "RunMicrotasks");
    // TRACE_EVENT_CALL_STATS_SCOPED(this, "v8", "V8.RunMicrotasks");

    HandleScope scope(isolate);
    MaybeHandle<Object> maybe_exception;
    MaybeHandle<Object> maybe_result = Execution::RunMicrotasks(
        isolate, Execution::MessageHandling::kReport, &maybe_exception);
    // If execution is terminating, bail out, clean up, and propagate to
    // TryCatch scope.
    if (maybe_result.is_null() && maybe_exception.is_null()) {
      set_pending_microtasks(
          ReadOnlyRoots(isolate->heap()).empty_fixed_array());
      set_pending_microtask_count(0);
      // isolate->handle_scope_implementer()->LeaveMicrotaskContext();
      // isolate->SetTerminationOnExternalTryCatch();
    }
    CHECK_EQ(0, pending_microtask_count());
    CHECK_EQ(0, pending_microtasks()->length());
    set_is_running(false);
  }
  FireMicrotasksCompletedCallbacks(isolate);
}

void MicrotaskQueue::AddMicrotasksCompletedCallback(
    Isolate* isolate, MicrotasksCompletedCallbackWithData callback,
    void* data) {
  Handle<FixedArray> callbacks(microtasks_completed_callbacks(), isolate);

  Handle<CallbackTask> callback_task = isolate->factory()->NewCallbackTask(
      isolate->factory()->NewForeign(reinterpret_cast<Address>(callback)),
      isolate->factory()->NewForeign(reinterpret_cast<Address>(data)));
  callbacks = isolate->factory()->CopyFixedArrayAndGrow(callbacks, 1);
  callbacks->set(callbacks->length() - 1, *callback_task);

  set_microtasks_completed_callbacks(*callbacks);
}

void MicrotaskQueue::RemoveMicrotasksCompletedCallback(
    Isolate* isolate, MicrotasksCompletedCallbackWithData callback,
    void* data) {
  Handle<FixedArray> callbacks(microtasks_completed_callbacks(), isolate);

  int found = -1;
  for (int i = 0; i < callbacks->length(); ++i) {
    Handle<CallbackTask> task(CallbackTask::cast(callbacks->get(i)), isolate);
    auto stored_callback =
        reinterpret_cast<MicrotasksCompletedCallbackWithData>(
            task->callback()->foreign_address());
    auto stored_data = reinterpret_cast<void*>(task->data()->foreign_address());
    if (stored_callback == callback && stored_data == data) {
      found = i;
      break;
    }
  }

  if (found == -1) return;

  if (callbacks->length() == 1) {
    set_microtasks_completed_callbacks(
        ReadOnlyRoots(isolate->heap()).empty_fixed_array());
    return;
  }

  Handle<FixedArray> new_callbacks =
      isolate->factory()->NewFixedArray(callbacks->length() - 1);
  for (int i = 0; i < callbacks->length(); ++i) {
    if (i != found)
      new_callbacks->set(i < found ? i : i - 1, callbacks->get(i));
  }
  set_microtasks_completed_callbacks(*new_callbacks);
}

void MicrotaskQueue::FireMicrotasksCompletedCallbacks(Isolate* isolate) {
  Handle<FixedArray> callbacks(microtasks_completed_callbacks(), isolate);
  for (int i = 0; i < callbacks->length(); ++i) {
    Handle<CallbackTask> task(CallbackTask::cast(callbacks->get(i)), isolate);
    auto callback = reinterpret_cast<MicrotasksCompletedCallbackWithData>(
        task->callback()->foreign_address());
    auto data = reinterpret_cast<void*>(task->data()->foreign_address());
    callback(data);
  }
}

}  // namespace internal
}  // namespace v8
