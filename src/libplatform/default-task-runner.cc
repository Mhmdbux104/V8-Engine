// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-platform.h"

namespace v8 {
void TaskRunnerDefaultImpl::CallOnBackgroundThread(
    std::unique_ptr<Task> task, TaskRunner::ExpectedRuntime expected_runtime) {
  platform_->CallOnBackgroundThread(
      task.release(), static_cast<Platform::ExpectedRuntime>(expected_runtime));
}

void TaskRunnerDefaultImpl::CallOnForegroundThread(std::unique_ptr<Task> task) {
  platform_->CallOnForegroundThread(isolate_, task.release());
}

void TaskRunnerDefaultImpl::CallDelayedOnForegroundThread(
    std::unique_ptr<Task> task, double delay_in_seconds) {
  platform_->CallDelayedOnForegroundThread(isolate_, task.release(),
                                           delay_in_seconds);
}

void TaskRunnerDefaultImpl::CallIdleOnForegroundThread(
    std::unique_ptr<IdleTask> task) {
  platform_->CallIdleOnForegroundThread(isolate_, task.release());
}
}  //  namespace v8
