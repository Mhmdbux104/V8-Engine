// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/tracing/perfetto-shared-memory.h"
#include "src/base/template-utils.h"

namespace v8 {
namespace platform {
namespace tracing {

PerfettoSharedMemory::PerfettoSharedMemory(size_t size) : size_(size) {
  // Use valloc to get page-aligned memory. Some perfetto internals rely on
  // that for madvise()-ing unused memory.
  start_ = valloc(size);
}

std::unique_ptr<::perfetto::SharedMemory>
PerfettoSharedMemoryFactory::CreateSharedMemory(size_t size) {
  return base::make_unique<PerfettoSharedMemory>(size);
}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
