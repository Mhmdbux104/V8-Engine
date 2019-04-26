// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/tracing/perfetto-tracing-context.h"

#include "perfetto/tracing/core/trace_writer.h"
#include "src/libplatform/tracing/perfetto-json-consumer.h"
#include "src/libplatform/tracing/perfetto-producer.h"
#include "src/libplatform/tracing/perfetto-tasks.h"

namespace v8 {
namespace platform {
namespace tracing {

thread_local size_t PerfettoTracingContext::unfinished_stack_index_ = 0;
thread_local TempTraceRecord
    PerfettoTracingContext::unfinished_complete_events_[kCompleteStackSize];

// static
PerfettoTracingContext* PerfettoTracingContext::GetInstance() {
  static PerfettoTracingContext* instance = new PerfettoTracingContext();
  return instance;
}

void PerfettoTracingContext::SetUp(
    std::unique_ptr<::perfetto::TracingService> service,
    std::unique_ptr<PerfettoProducer> producer,
    std::unique_ptr<PerfettoJSONConsumer> consumer) {
  service_ = std::move(service);
  producer_ = std::move(producer);
  consumer_ = std::move(consumer);
}

void PerfettoTracingContext::TearDown() {
  // Finish all of the tasks such as existing AddTraceEvent calls. These
  // require the data structures below to work properly, so keep them alive
  // until the tasks are done. Then turn off recording so that new trace
  // events are ignored and we can tear down the data structures.
  task_runner_->FinishImmediateTasks();
  StopRecording();

  task_runner_->PostTask([this] {
    // Causes each thread-local writer to be deleted which will trigger a
    // final Flush() on each writer as well.
    writers_to_finalize_.clear();

    // Trigger the consumer to finish.
    consumer_->service_endpoint()->ReadBuffers();

    consumer_.reset();
    producer_.reset();
    service_.reset();
  });

  // Finish the above task, and any callbacks that were triggered.
  task_runner_->FinishImmediateTasksAndTerminate();
  task_runner_.reset();

  trace_file_.close();
}

PerfettoTracingContext::~PerfettoTracingContext() {
  base::Thread::DeleteThreadLocalKey(writer_key_);
}

::perfetto::TraceWriter*
PerfettoTracingContext::GetOrCreateThreadLocalWriter() {
  DCHECK(recording());
  if (base::Thread::HasThreadLocal(writer_key_))
    return static_cast<::perfetto::TraceWriter*>(
        base::Thread::GetExistingThreadLocal(writer_key_));

  std::unique_ptr<::perfetto::TraceWriter> tw = producer_->CreateTraceWriter();

  ::perfetto::TraceWriter* writer = tw.get();
  // We don't have thread-local storage destructors but we need to delete each
  // thread local TraceWriter, so that they can release the trace buffer chunks
  // they are holding on to. To do this, we keep a vector of all writers that we
  // create so they can be deleted when tracing is stopped.
  {
    base::MutexGuard guard(&writers_mutex_);
    writers_to_finalize_.push_back(std::move(tw));
  }

  base::Thread::SetThreadLocal(writer_key_, writer);
  return writer;
}

std::ofstream& PerfettoTracingContext::TraceFile() {
  if (!trace_file_.is_open()) trace_file_.open("v8_perfetto_trace.json");
  return trace_file_;
}

PerfettoTaskRunner* PerfettoTracingContext::TaskRunner() {
  // |task_runner_| will be nullptr after TearDown() is called but before
  // SetUp() is called. We initialize it lazily here because SetUp() is called
  // within a posted task and thus needs the task runner.
  if (!task_runner_) {
    task_runner_ = base::make_unique<PerfettoTaskRunner>();
  }
  return task_runner_.get();
}

void PerfettoTracingContext::StopRecording() {
  DCHECK(recording());
  recording_.store(false);
}

void PerfettoTracingContext::StartRecording() {
  DCHECK(!recording());
  recording_.store(true);
  recording_started_semaphore_.Signal();
}

TempTraceRecord* PerfettoTracingContext::NewUnfinishedCompleteEvent(
    uint64_t* index_out) {
  if (unfinished_stack_index_ == kCompleteStackSize) return nullptr;
  *index_out = unfinished_stack_index_;
  return &unfinished_complete_events_[unfinished_stack_index_++];
}

TempTraceRecord* PerfettoTracingContext::GetAndRemoveEventByHandle(
    uint64_t handle) {
  CHECK_EQ(handle, unfinished_stack_index_ - 1);
  return &unfinished_complete_events_[--unfinished_stack_index_];
}

bool PerfettoTracingContext::recording() const { return recording_.load(); }

PerfettoTracingContext::PerfettoTracingContext()
    : task_runner_(base::make_unique<PerfettoTaskRunner>()),
      writer_key_(base::Thread::CreateThreadLocalKey()),
      recording_started_semaphore_(0) {}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
