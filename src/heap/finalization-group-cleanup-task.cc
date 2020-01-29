// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/finalization-group-cleanup-task.h"

#include "src/execution/frames.h"
#include "src/execution/v8threads.h"
#include "src/heap/heap-inl.h"
#include "src/objects/js-weak-refs-inl.h"
#include "src/tracing/trace-event.h"

namespace v8 {
namespace internal {

FinalizationGroupCleanupTask::FinalizationGroupCleanupTask(Heap* heap)
    : CancelableTask(heap->isolate()), heap_(heap) {}

void FinalizationGroupCleanupTask::SlowAssertNoActiveJavaScript() {
#ifdef ENABLE_SLOW_DCHECKS
  class NoActiveJavaScript : public ThreadVisitor {
   public:
    void VisitThread(Isolate* isolate, ThreadLocalTop* top) override {
      for (StackFrameIterator it(isolate, top); !it.done(); it.Advance()) {
        DCHECK(!it.frame()->is_java_script());
      }
    }
  };
  NoActiveJavaScript no_active_js_visitor;
  Isolate* isolate = heap_->isolate();
  no_active_js_visitor.VisitThread(isolate, isolate->thread_local_top());
  isolate->thread_manager()->IterateArchivedThreads(&no_active_js_visitor);
#endif  // ENABLE_SLOW_DCHECKS
}

void FinalizationGroupCleanupTask::RunInternal() {
  Isolate* isolate = heap_->isolate();
  DCHECK(!isolate->host_cleanup_finalization_group_callback());
  SlowAssertNoActiveJavaScript();

  TRACE_EVENT_CALL_STATS_SCOPED(isolate, "v8",
                                "V8.FinalizationGroupCleanupTask");

  HandleScope handle_scope(isolate);
  Handle<JSFinalizationGroup> finalization_group =
      heap_->TakeOneDirtyJSFinalizationGroup().ToHandleChecked();
  Handle<Context> context(Context::cast(finalization_group->native_context()),
                          isolate);

  // Because FinalizationGroup cleanup callbacks are scheduled within V8 and do
  // not go through API, so manually check execution termination. Do this after
  // taking a dirty FinalizationGroup.
  if (reinterpret_cast<v8::Isolate*>(isolate)->IsExecutionTerminating()) return;

  Handle<Object> callback(finalization_group->cleanup(), isolate);
  v8::Context::Scope context_scope(v8::Utils::ToLocal(context));

  finalization_group->SetCleanupTaskId(CancelableTaskManager::kInvalidTaskId);

  // Since automatically scheduled FinalizationGroup cleanup callbacks are
  // invoked from an empty JS stack, exceptions are reported via the
  // message handler. This is ensured by the verbose TryCatch.
  bool is_termination = false;
  {
    v8::TryCatch catcher(reinterpret_cast<v8::Isolate*>(isolate));
    catcher.SetVerbose(true);

    if (JSFinalizationGroup::Cleanup(isolate, finalization_group, callback)
            .IsNothing()) {
      DCHECK(isolate->has_pending_exception());
      if (isolate->pending_exception() ==
          ReadOnlyRoots(isolate).termination_exception()) {
        is_termination = true;
      } else {
        isolate->OptionalRescheduleException(true);
      }
    }
  }

  if (is_termination) {
    // Execution is terminating; propagate to outer TryCatch scope.
    isolate->OptionalRescheduleException(false);
  }
}

}  // namespace internal
}  // namespace v8
