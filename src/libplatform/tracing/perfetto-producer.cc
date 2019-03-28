// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/tracing/perfetto-producer.h"

#include "perfetto/tracing/core/data_source_config.h"
#include "perfetto/tracing/core/data_source_descriptor.h"
#include "perfetto/tracing/core/trace_writer.h"
#include "src/libplatform/tracing/perfetto-tasks.h"
#include "src/libplatform/tracing/perfetto-tracing-context.h"

namespace v8 {
namespace platform {
namespace tracing {

void PerfettoProducer::OnConnect() {
  ::perfetto::DataSourceDescriptor ds_desc;
  ds_desc.set_name("v8.trace_events");
  PerfettoTracingContext::GetInstance()->task_runner()->PostTask(
      [this, ds_desc] {
        service_endpoint_->RegisterDataSource(ds_desc);
        PerfettoTracingContext::GetInstance()->set_recording(true);
      });
}

void PerfettoProducer::StartDataSource(
    ::perfetto::DataSourceInstanceID, const ::perfetto::DataSourceConfig& cfg) {
  target_buffer_.store(cfg.target_buffer(), std::memory_order_release);
}

std::unique_ptr<::perfetto::TraceWriter> PerfettoProducer::CreateTraceWriter()
    const {
  uint32_t buffer = target_buffer_.load(std::memory_order_acquire);
  CHECK_NE(0, buffer);
  return service_endpoint_->CreateTraceWriter(buffer);
}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
