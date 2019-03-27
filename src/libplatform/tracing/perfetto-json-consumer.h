// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_JSON_CONSUMER_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_JSON_CONSUMER_H_

#include <ostream>

#include "perfetto/tracing/core/consumer.h"
#include "perfetto/tracing/core/tracing_service.h"

namespace perfetto {
class TraceConfig;
class TracePacket;

namespace protos {
class ChromeTraceEvent_Arg;
class TracePacket;
}  // namespace protos
}  // namespace perfetto

namespace v8 {
namespace platform {
namespace tracing {

class PerfettoJSONConsumer : public ::perfetto::Consumer {
 public:
  std::unique_ptr<::perfetto::TracingService::ConsumerEndpoint> svc_endpoint;

  explicit PerfettoJSONConsumer(std::ostream& stream);
  ~PerfettoJSONConsumer() override;

 private:
  // ::perfetto::Consumer implementation
  void OnConnect() override {}
  void OnDisconnect() override {}
  void OnTracingDisabled() override {}

  void OnTraceData(std::vector<::perfetto::TracePacket> packets,
                   bool has_more) override;

  void OnDetach(bool success) override {}
  void OnAttach(bool success, const ::perfetto::TraceConfig&) override {}
  void OnTraceStats(bool success, const ::perfetto::TraceStats&) override {}
  void OnObservableEvents(const ::perfetto::ObservableEvents&) override {}

  // Internal implementation
  void AppendJSONString(const char* str);
  void AppendArgValue(const ::perfetto::protos::ChromeTraceEvent_Arg& arg);
  void ProcessPacket(const ::perfetto::protos::TracePacket& packet);

  std::ostream& stream_;
  bool append_comma_ = false;
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_JSON_CONSUMER_H_
