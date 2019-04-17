// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_

#include <atomic>
#include <fstream>
#include <memory>
#include <vector>

#include "src/base/platform/platform.h"

namespace perfetto {
class TraceWriter;
class TracingService;
}  // namespace perfetto

namespace v8 {
namespace platform {
namespace tracing {

// Breaks the cyclic dependency between PerfettoProducer and
// PerfettoTracingContext
class PerfettoJSONConsumer;
class PerfettoProducer;
class PerfettoTaskRunner;

// A global object that stores the state needed to perform tracing.
class PerfettoTracingContext {
 public:
  static PerfettoTracingContext* GetInstance();

  void SetUp(std::unique_ptr<::perfetto::TracingService> service,
             std::unique_ptr<PerfettoProducer> producer,
             std::unique_ptr<PerfettoJSONConsumer> consumer);

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread.
  void TearDown();

  ~PerfettoTracingContext();

  // Each thread that wants to trace should call this to get their TraceWriter.
  // PerfettoTracingContext creates and owns the TraceWriter.
  ::perfetto::TraceWriter* GetOrCreateTLSWriter();

  std::ofstream& trace_file();

  PerfettoTaskRunner* task_runner();
  PerfettoProducer* producer() const { return producer_.get(); }
  PerfettoJSONConsumer* consumer() const { return consumer_.get(); }
  ::perfetto::TracingService* service() const { return service_.get(); }

  bool recording() const;
  void set_recording(bool recording);

 private:
  PerfettoTracingContext();

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoJSONConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey tls_writer_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  std::atomic_bool recording_{false};

  // TODO(petermarshall): pass this in instead.
  std::ofstream trace_file_;

  DISALLOW_COPY_AND_ASSIGN(PerfettoTracingContext);
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
