// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_

#include <atomic>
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

class PerfettoConsumer;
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
             std::unique_ptr<PerfettoConsumer> consumer);

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread. Called when stopping tracing.
  void TearDown();

  ~PerfettoTracingContext();

  // Each thread that wants to trace should call this to get their TraceWriter.
  // PerfettoTracingContext creates and owns the TraceWriter.
  ::perfetto::TraceWriter* GetOrCreateThreadLocalWriter();

  // Get the current task runner. Can be called before SetUp().
  PerfettoTaskRunner* TaskRunner();
  PerfettoProducer* producer() const { return producer_.get(); }
  PerfettoConsumer* consumer() const { return consumer_.get(); }
  ::perfetto::TracingService* service() const { return service_.get(); }

  bool recording() const;
  void set_recording(bool recording);

 private:
  PerfettoTracingContext();

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey writer_key_;
  base::Mutex writers_mutex_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  std::atomic_bool recording_{false};

  DISALLOW_COPY_AND_ASSIGN(PerfettoTracingContext);
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
