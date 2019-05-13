// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTROLLER_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTROLLER_H_

#include <atomic>
#include <fstream>
#include <memory>
#include <vector>

#include "include/libplatform/v8-tracing.h"  // For kTraceMaxNumArgs
#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/semaphore.h"

namespace perfetto {
class TraceConfig;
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

// This is the top-level interface for performing tracing with perfetto. The
// user of this class should call StartTracing() to start tracing, and
// StopTracing() to stop it. To write trace events, the user can obtain a
// thread-local TraceWriter object using GetOrCreateThreadLocalWriter().
class PerfettoTracingController {
 public:
  PerfettoTracingController();

  // Blocks and sets up all required data structures for tracing. It is safe to
  // call GetOrCreateThreadLocalWriter() to obtain thread-local TraceWriters for
  // writing trace events once this call returns.
  void StartTracing(const ::perfetto::TraceConfig& trace_config);

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread.
  void StopTracing();

  ~PerfettoTracingController();

  // Each thread that wants to trace should call this to get their TraceWriter.
  // PerfettoTracingController creates and owns the TraceWriter.
  ::perfetto::TraceWriter* GetOrCreateThreadLocalWriter();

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
  // Signals the producer_ready_semaphore_.
  void OnProducerReady();

  // PerfettoProducer is the only class allowed to call OnProducerReady().
  friend class PerfettoProducer;

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoJSONConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey writer_key_;
  base::Mutex writers_mutex_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  // A semaphore that is signalled when StartRecording is called. StartTracing
  // waits on this semaphore to be notified when the tracing service is ready to
  // receive trace events.
  base::Semaphore producer_ready_semaphore_;
  base::Semaphore consumer_finished_semaphore_;

  // TODO(petermarshall): pass this in instead.
  std::ofstream trace_file_;

  static constexpr size_t kCompleteStackSize = 30;

  // Thread-local stack of unfinished 'Complete' events.
  thread_local static TempTraceRecord
      unfinished_complete_events_[kCompleteStackSize];
  // Index of the next free slot in unfinished_complete_events_. There are no
  // free slots if unfinished_stack_index_ == kCompleteStackSize.
  thread_local static size_t unfinished_stack_index_;

  DISALLOW_COPY_AND_ASSIGN(PerfettoTracingController);
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTROLLER_H_
