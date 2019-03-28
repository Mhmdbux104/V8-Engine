// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_

#include <atomic>
#include <memory>
#include <vector>

#include "src/base/platform/platform.h"
// #include "src/libplatform/tracing/perfetto-producer.h"

namespace perfetto {
class TraceWriter;
class TracingService;
}  // namespace perfetto

namespace v8 {
namespace platform {
namespace tracing {

// Breaks the cyclic dependency between PerfettoProducer and
// PerfettoTracingContext
class PerfettoConsumer;
class PerfettoProducer;
class PerfettoTaskRunner;

class PerfettoTracingContext {
 public:
  static PerfettoTracingContext* GetInstance();

  void SetUp(std::unique_ptr<::perfetto::TracingService> service,
             std::unique_ptr<PerfettoProducer> producer,
             std::unique_ptr<PerfettoConsumer> consumer);

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread.
  void TearDown();

  ~PerfettoTracingContext();

  ::perfetto::TraceWriter* GetOrCreateTLSWriter();

  PerfettoTaskRunner* task_runner();
  PerfettoProducer* producer() const { return producer_.get(); }
  PerfettoConsumer* consumer() const { return consumer_.get(); }
  ::perfetto::TracingService* service() const { return service_.get(); }

  // TODO(petermarshall): relaxed?
  void set_recording(bool recording) { recording_.store(recording); }

  bool recording() { return recording_.load(); }

 private:
  PerfettoTracingContext();

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey tls_writer_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  std::atomic_bool recording_{false};
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_TRACING_CONTEXT_H_
