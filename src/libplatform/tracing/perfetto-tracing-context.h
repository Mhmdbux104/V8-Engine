// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_

#include <atomic>
#include <fstream>
#include <memory>
#include <vector>

#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"

namespace perfetto {
class TraceWriter;
class TracingService;
}  // namespace perfetto

namespace v8 {
namespace platform {
namespace tracing {

class PerfettoJSONConsumer;
class PerfettoProducer;
class PerfettoTaskRunner;

// A global object that stores the state needed to perform tracing. There is one
// PerfettoTracingContext per-process. SetUp() is called when tracing is
// started, and TearDown() is called when tracing is stopped. The single
// instance of this object can go through multiple SetUp()/TearDown() cycles if
// tracing is started/stopped multiple times.
class PerfettoTracingContext {
 public:
  static PerfettoTracingContext* GetInstance();

  // Called when starting tracing with the given service.
  void SetUp(std::unique_ptr<::perfetto::TracingService> service,
             std::unique_ptr<PerfettoProducer> producer,
             std::unique_ptr<PerfettoJSONConsumer> consumer);

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread. Called when stopping tracing.
  void TearDown();

  ~PerfettoTracingContext();

  // Each thread that wants to trace should call this to get their TraceWriter.
  // PerfettoTracingContext creates and owns the TraceWriter.
  ::perfetto::TraceWriter* GetOrCreateThreadLocalWriter();

  // Get the current file used for the output of tracing by the JSON Consumer.
  // Can be called before SetUp().
  std::ofstream& TraceFile();

  // Get the current task runner. Can be called before SetUp().
  PerfettoTaskRunner* TaskRunner();
  PerfettoProducer* producer() const { return producer_.get(); }
  PerfettoJSONConsumer* consumer() const { return consumer_.get(); }
  ::perfetto::TracingService* service() const { return service_.get(); }

  // Whether the tracing service is fully initialized. Once this is true,
  // GetOrCreateThreadLocalWriter() can be called to obtain the TraceWriter
  // needed to start recording trace events.
  bool recording() const;
  // Sets recording = false.
  void StopRecording();
  // Sets recording = true and signals the recording_started_semaphore_.
  void StartRecording();

  // A semaphore that is signalled when StartRecording is called. Callers can
  // wait on this semaphore rather than polling recording() to be notified when
  // the tracing service is ready to receive trace events.
  base::Semaphore* RecordingStartedSemaphore() {
    return &recording_started_semaphore_;
  }

 private:
  PerfettoTracingContext();

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoJSONConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey writer_key_;
  base::Mutex writers_mutex_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  std::atomic_bool recording_{false};
  base::Semaphore recording_started_semaphore_;

  // TODO(petermarshall): pass this in instead.
  std::ofstream trace_file_;

  DISALLOW_COPY_AND_ASSIGN(PerfettoTracingContext);
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
