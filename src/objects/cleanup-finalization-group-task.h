// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_
#define V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_

#include "include/v8-platform.h"
#include "src/handles/global-handles.h"
#include "src/handles/handles.h"
#include "src/objects/contexts.h"
#include "src/objects/js-weak-refs.h"

namespace v8 {
namespace internal {

class CleanupFinalizationGroupTask : public Task {
 public:
  CleanupFinalizationGroupTask(Isolate* isolate, Handle<JSFinalizationGroup> fg)
      : isolate_(isolate), fg_(fg) {}

  void Run() final {
    HandleScope local(isolate_);
    DCHECK(!fg_.is_null());

    Handle<Object> callback(fg_->cleanup(), isolate_);
    fg_->set_scheduled_for_cleanup(false);

    bool has_exception =
        JSFinalizationGroup::Cleanup(isolate_, fg_, callback).IsNothing();
    GlobalHandles::Destroy(fg_.location());
    fg_ = Handle<JSFinalizationGroup>();

    // TODO(ulan): How do we propogate this? The IdleTask::Run doesn't
    // return anything to signal failure. Should the embedder always
    // wrap tasks in a TryCatch and check it's value?
    USE(has_exception);
  }

  ~CleanupFinalizationGroupTask() {
    if (!fg_.is_null()) {
      GlobalHandles::Destroy(fg_.location());
    }
  }

 private:
  Isolate* isolate_;
  Handle<JSFinalizationGroup> fg_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_
