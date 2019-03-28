// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/tracing/perfetto-tracing-context.h"

#include "perfetto/tracing/core/trace_writer.h"
#include "src/libplatform/tracing/perfetto-consumer.h"
#include "src/libplatform/tracing/perfetto-producer.h"
#include "src/libplatform/tracing/perfetto-tasks.h"

namespace v8 {
namespace platform {
namespace tracing {

// static
PerfettoTracingContext* PerfettoTracingContext::GetInstance() {
  static PerfettoTracingContext* instance = new PerfettoTracingContext();
  return instance;
}

void PerfettoTracingContext::SetUp(
    std::unique_ptr<::perfetto::TracingService> service,
    std::unique_ptr<PerfettoProducer> producer,
    std::unique_ptr<PerfettoConsumer> consumer) {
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
  set_recording(false);

  PerfettoConsumer* consumer = consumer_.release();
  PerfettoProducer* producer = producer_.release();
  ::perfetto::TracingService* service = service_.release();

  task_runner_->PostTask([consumer, producer, service, this] {
    // Causes each thread-local writer to be destructed which will trigger a
    // final Flush() on each writer as well.
    writers_to_finalize_.clear();

    consumer->~PerfettoConsumer();
    // TODO(petermarshall): Destroying the producer on the task runner thread
    // causes thread checker issues because the owned SharedMemoryArbiterImpl
    // was created on the main thread (see crbug.com/935550).
    producer->~PerfettoProducer();
    service->~TracingService();
  });

  // Finish the above task, and any callbacks that were triggered.
  task_runner_->FinishImmediateTasksAndTerminate();
  task_runner_.reset();
}

PerfettoTracingContext::~PerfettoTracingContext() {
  base::Thread::DeleteThreadLocalKey(tls_writer_);
}

::perfetto::TraceWriter* PerfettoTracingContext::GetOrCreateTLSWriter() {
  if (base::Thread::HasThreadLocal(tls_writer_))
    return static_cast<::perfetto::TraceWriter*>(
        base::Thread::GetExistingThreadLocal(tls_writer_));

  std::unique_ptr<::perfetto::TraceWriter> tw = producer_->CreateTraceWriter();

  ::perfetto::TraceWriter* writer = tw.get();
  // TODO(petermarshall): This finalization mechanism doesn't really work,
  // because if the thread has already died, we can't call the destructor of
  // the TraceWriter which is stored in the TLS of that thread.
  writers_to_finalize_.push_back(std::move(tw));

  // TODO(petermarshall): Use posix TLS per-thread destructors? V8's platform
  // doesn't seem to have them.
  base::Thread::SetThreadLocal(tls_writer_, writer);
  return writer;
}

PerfettoTaskRunner* PerfettoTracingContext::task_runner() {
  // |task_runner_| will be nullptr after TearDown() is called but before
  // SetUp() is called. We intialize it lazily here because SetUp() is called
  // within a posted task and thus needs the task runner.
  if (!task_runner_) {
    task_runner_ = base::make_unique<PerfettoTaskRunner>();
  }
  return task_runner_.get();
}

void PerfettoTracingContext::set_recording(bool recording) {
  recording_.store(recording, std::memory_order_release);
}

bool PerfettoTracingContext::recording() const {
  return recording_.load(std::memory_order_acquire);
}

PerfettoTracingContext::PerfettoTracingContext()
    : task_runner_(base::make_unique<PerfettoTaskRunner>()),
      tls_writer_(base::Thread::CreateThreadLocalKey()) {}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
