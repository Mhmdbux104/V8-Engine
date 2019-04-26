// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_

#include <atomic>
#include <fstream>
#include <memory>
#include <vector>

#include "include/libplatform/v8-tracing.h"  // For kTraceMaxNumArgs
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

struct TempTraceRecord {
  const char* name;
  int64_t timestamp;
  char phase;
  int thread_id;
  uint64_t duration;
  uint64_t thread_duration;
  const char* scope;
  uint64_t id;
  unsigned int flags;
  const uint8_t* category_enabled_flag;
  int process_id;
  int64_t thread_timestamp;
  uint64_t bind_id;
  int num_args;
  const char* arg_names[kTraceMaxNumArgs];
  uint8_t arg_types[kTraceMaxNumArgs];
  uint64_t arg_values[kTraceMaxNumArgs];
  // Takes ownerships of these convertables.
  v8::ConvertableToTraceFormat* arg_convertables[kTraceMaxNumArgs];

  void UpdateDuration(int64_t now_timestamp, int64_t now_thread_timestamp) {
    duration = now_timestamp - timestamp;
    thread_duration = now_thread_timestamp - thread_timestamp;
  }
};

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

  // Adds a TempTraceRecord to the unfinished event stack. Sets |index_out| to
  // the index of the TempTraceRecord on the event stack. If the stack is full,
  // returns nullptr and does not set index_out.
  TempTraceRecord* NewUnfinishedCompleteEvent(uint64_t* index_out);

  // Retrieves a TempTraceRecord from the unfinished event stack. The handle
  // must reference the top object in the stack. Removes the object from the
  // stack; calling NewUnfinishedCompleteEvent() will invalidate the result of
  // this function.
  TempTraceRecord* GetAndRemoveEventByHandle(uint64_t handle);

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

  static constexpr size_t kCompleteStackSize = 30;

  // Thread-local stack of unfinished 'Complete' events.
  thread_local static TempTraceRecord
      unfinished_complete_events_[kCompleteStackSize];
  // Index of the next free slot in unfinished_complete_events_. There are no
  // free slots if unfinished_stack_index_ == kCompleteStackSize.
  thread_local static size_t unfinished_stack_index_;

  DISALLOW_COPY_AND_ASSIGN(PerfettoTracingContext);
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
