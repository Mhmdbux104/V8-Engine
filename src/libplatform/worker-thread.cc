// Copyright 2013 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/worker-thread.h"

#include "include/v8-platform.h"
#include "src/libplatform/task-queue.h"

namespace v8 {
namespace platform {

#if V8_OS_AIX
v8::base::Mutex task_destructor_lock_;
#endif

WorkerThread::WorkerThread(TaskQueue* queue)
    : Thread(Options("V8 WorkerThread")), queue_(queue) {
  CHECK(Start());
}

WorkerThread::~WorkerThread() {
  Join();
}

void WorkerThread::Run() {
  while (std::unique_ptr<Task> task = queue_->GetNext()) {
    task->Run();
#if V8_OS_AIX
    {
      v8::base::MutexGuard lock_guard(&task_destructor_lock_);
      task.reset(nullptr);
    }
#endif
  }
}

}  // namespace platform
}  // namespace v8
