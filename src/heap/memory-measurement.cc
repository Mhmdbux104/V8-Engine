// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/memory-measurement.h"

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/api/api.h"
#include "src/execution/isolate-inl.h"
#include "src/execution/isolate.h"
#include "src/heap/factory-inl.h"
#include "src/heap/factory.h"
#include "src/heap/incremental-marking.h"
#include "src/heap/marking-worklist.h"
#include "src/objects/js-promise-inl.h"
#include "src/objects/js-promise.h"
#include "src/tasks/task-utils.h"

namespace v8 {
namespace internal {

MemoryMeasurement::MemoryMeasurement(Isolate* isolate) : isolate_(isolate) {}

bool MemoryMeasurement::EnqueueRequest(
    Handle<JSPromise> promise, v8::MeasureMemoryMode mode,
    v8::MeasureMemoryExecution execution,
    const std::vector<Handle<NativeContext>> contexts,
    v8::MeasureMemoryCompletionCallback callback) {
  int length = static_cast<int>(contexts.size());
  Handle<WeakFixedArray> weak_contexts =
      isolate_->factory()->NewWeakFixedArray(length);
  for (int i = 0; i < length; ++i) {
    weak_contexts->Set(i, HeapObjectReference::Weak(*contexts[i]));
  }
  Handle<JSPromise> global_promise =
      isolate_->global_handles()->Create(*promise);
  Handle<WeakFixedArray> global_weak_contexts =
      isolate_->global_handles()->Create(*weak_contexts);
  Request request = {next_id_++,
                     global_promise,
                     global_weak_contexts,
                     std::vector<size_t>(length),
                     0u,
                     mode,
                     callback};
  received_.push_back(request);
  if (FLAG_trace_measure_memory) {
    isolate_->PrintWithTimestamp(
        "Measure memory: received request #%zu from context ", request.id);
    contexts[0]->security_token().ShortPrint();
    PrintF("\n");
  }
  if (execution == v8::MeasureMemoryExecution::kEager) {
    Heap* heap = isolate_->heap();
    if (!heap->incremental_marking()->IsStopped()) {
      heap->FinalizeIncrementalMarkingAtomically(
          GarbageCollectionReason::kMeasureMemory);
    }
    heap->StartIncrementalMarking(Heap::kNoGCFlags,
                                  GarbageCollectionReason::kMeasureMemory);
  } else {
    ScheduleGCTask();
  }
  return true;
}

std::vector<Address> MemoryMeasurement::StartProcessing() {
  std::unordered_set<Address> unique_contexts;
  DCHECK(processing_.empty());
  processing_ = std::move(received_);
  for (const auto& request : processing_) {
    Handle<WeakFixedArray> contexts = request.contexts;
    for (int i = 0; i < contexts->length(); i++) {
      HeapObject context;
      if (contexts->Get(i).GetHeapObject(&context)) {
        unique_contexts.insert(context.ptr());
      }
    }
    if (FLAG_trace_measure_memory) {
      isolate_->PrintWithTimestamp(
          "Measure memory: started processing request #%zu\n", request.id);
    }
  }
  return std::vector<Address>(unique_contexts.begin(), unique_contexts.end());
}

void MemoryMeasurement::FinishProcessing(const NativeContextStats& stats) {
  while (!processing_.empty()) {
    Request request = processing_.front();
    processing_.pop_front();
    for (int i = 0; i < static_cast<int>(request.sizes.size()); i++) {
      HeapObject context;
      if (!request.contexts->Get(i).GetHeapObject(&context)) {
        continue;
      }
      request.sizes[i] = stats.Get(context.ptr());
    }
    request.shared = stats.Get(MarkingWorklists::kSharedContext);
    done_.push_back(request);
    if (FLAG_trace_measure_memory) {
      isolate_->PrintWithTimestamp(
          "Measure memory: calculated result for request #%zu\n", request.id);
    }
  }
  ScheduleReportingTask();
}

void MemoryMeasurement::ScheduleReportingTask() {
  if (reporting_task_pending_) return;
  reporting_task_pending_ = true;
  auto taskrunner = V8::GetCurrentPlatform()->GetForegroundTaskRunner(
      reinterpret_cast<v8::Isolate*>(isolate_));
  taskrunner->PostTask(MakeCancelableTask(isolate_, [this] {
    reporting_task_pending_ = false;
    ReportResults();
  }));
}

void MemoryMeasurement::ScheduleGCTask() {
  if (gc_task_pending_) return;
  gc_task_pending_ = true;
  auto taskrunner = V8::GetCurrentPlatform()->GetForegroundTaskRunner(
      reinterpret_cast<v8::Isolate*>(isolate_));
  taskrunner->PostDelayedTask(
      MakeCancelableTask(
          isolate_,
          [this] {
            gc_task_pending_ = false;
            if (isolate_->heap()->incremental_marking()->IsStopped()) {
              isolate_->heap()->StartIncrementalMarking(
                  Heap::kNoGCFlags, GarbageCollectionReason::kMeasureMemory);
            } else {
              ScheduleGCTask();
            }
          }),
      kGCTaskDelayInSeconds);
}

void MemoryMeasurement::ReportResults() {
  while (!done_.empty()) {
    Request request = done_.front();
    done_.pop_front();
    HandleScope handle_scope(isolate_);
    std::vector<std::pair<v8::Local<v8::Context>, size_t>> sizes;
    DCHECK_EQ(request.sizes.size(),
              static_cast<size_t>(request.contexts->length()));
    for (int i = 0; i < request.contexts->length(); i++) {
      HeapObject raw_context;
      if (!request.contexts->Get(i).GetHeapObject(&raw_context)) {
        continue;
      }
      v8::Local<v8::Context> context = Utils::Convert<HeapObject, v8::Context>(
          handle(raw_context, isolate_));
      sizes.push_back(std::make_pair(context, request.sizes[i]));
    }
    v8::Local<v8::Promise::Resolver> promise =
        Utils::Convert<JSPromise, v8::Promise::Resolver>(
            handle(*request.promise, isolate_));
    request.callback(promise, request.mode, sizes, request.shared);
    if (FLAG_trace_measure_memory) {
      isolate_->PrintWithTimestamp(
          "Measure memory: reported result for request #%zu\n", request.id);
    }
  }
}

bool NativeContextInferrer::InferForJSFunction(Isolate* isolate,
                                               JSFunction function,
                                               Address* native_context) {
  if (function.has_context()) {
    *native_context = function.context().native_context().ptr();
    return true;
  }
  return false;
}

bool NativeContextInferrer::InferForJSObject(Isolate* isolate, Map map,
                                             JSObject object,
                                             Address* native_context) {
  if (map.instance_type() == JS_GLOBAL_OBJECT_TYPE) {
    Object maybe_context =
        JSGlobalObject::cast(object).native_context_unchecked();
    if (maybe_context.IsNativeContext()) {
      *native_context = maybe_context.ptr();
      return true;
    }
  }
  Object maybe_constructor = map.TryGetConstructor(isolate, 3);
  if (maybe_constructor.IsJSFunction()) {
    return InferForJSFunction(isolate, JSFunction::cast(maybe_constructor),
                              native_context);
  }
  return false;
}

void NativeContextStats::Clear() { size_by_context_.clear(); }

void NativeContextStats::Merge(const NativeContextStats& other) {
  for (const auto& it : other.size_by_context_) {
    size_by_context_[it.first] += it.second;
  }
}

}  // namespace internal
}  // namespace v8
