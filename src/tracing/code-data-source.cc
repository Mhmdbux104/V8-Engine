// Copyright 2023 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "src/tracing/code-data-source.h"

#include <atomic>
#include <string>
#include <utility>

#include "protos/perfetto/common/data_source_descriptor.gen.h"
#include "src/tracing/code-trace-context.h"
#include "src/tracing/trace-code.h"

PERFETTO_DEFINE_DATA_SOURCE_STATIC_MEMBERS(v8::internal::CodeDataSource,
                                           v8::internal::CodeDataSourceTraits);

namespace v8 {
namespace internal {

// static
void CodeDataSource::Register() {
  perfetto::DataSourceDescriptor desc;
  desc.set_name("code.v8.dev");
  Base::Register(desc);
}

void CodeDataSource::OnSetup(const SetupArgs&) {}

void CodeDataSource::OnStart(const StartArgs&) {
  CodeDataSource::Trace([](CodeDataSource::TraceContext trace_context) {
    if (auto ds = trace_context.GetDataSourceLocked();
        !ds.valid() ||
        ds->has_traced_builtins_.exchange(true, std::memory_order_relaxed)) {
      return;
    }

    const perfetto::base::TimeNanos timestamp = perfetto::base::GetBootTimeNs();
    for (int i = 0; i < Builtins::kBuiltinCount; i++) {
      CodeTraceContext ctx(
          TraceCodeUtils::NewTracePacket(trace_context, timestamp),
          trace_context.GetIncrementalState());
      const Builtin id = Builtins::FromInt(i);
      TraceCodeUtils::TraceBuiltin(std::move(ctx), id);
    }
  });
}

void CodeDataSource::OnStop(const StopArgs&) {}

}  // namespace internal
}  // namespace v8
