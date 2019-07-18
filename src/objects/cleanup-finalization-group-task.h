// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_
#define V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_

#include "include/v8-platform.h"
#include "src/objects/contexts.h"
#include "src/objects/js-weak-refs.h"

namespace v8 {
namespace internal {

class CleanupFinalizationGroupTask : public IdleTask {
 public:
  CleanupFinalizationGroupTask(Isolate* isolate, Handle<Context> native_context,
                               Handle<JSFinalizationGroup> fg)
      : isolate_(isolate), native_context_(native_context), fg_(fg) {}

  void Run(double deadline) final {
    HandleScope local(isolate_);

    Handle<Object> callback(fg_->cleanup(), isolate_);
    fg_->set_scheduled_for_cleanup(false);

    bool has_exception =
        JSFinalizationGroup::Cleanup(isolate_, native_context_, fg_, callback)
            .IsNothing();
    GlobalHandles::Destroy(fg_.location());
    GlobalHandles::Destroy(native_context_.location());

    // How do we propogate this?
    USE(has_exception);
  }

 private:
  Isolate* isolate_;
  Handle<Context> native_context_;
  Handle<JSFinalizationGroup> fg_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_CLEANUP_FINALIZATION_GROUP_TASK_H_
