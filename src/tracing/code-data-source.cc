// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/tracing/code-data-source.h"

#include <atomic>
#include <string>
#include <utility>

#include "perfetto/base/time.h"
#include "protos/perfetto/common/data_source_descriptor.gen.h"
#include "src/tracing/code-trace-context.h"
#include "src/tracing/perfetto-logger.h"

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
  PerfettoLogger::LogExistingCodeForAllIsolates();
}

void CodeDataSource::OnStop(const StopArgs&) {}

}  // namespace internal
}  // namespace v8
