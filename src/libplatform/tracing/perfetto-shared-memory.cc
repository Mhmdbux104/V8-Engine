// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/libplatform/tracing/perfetto-shared-memory.h"

#if !PERFETTO_BUILDFLAG(PERFETTO_OS_WIN)
#include <malloc.h>
#include <unistd.h>
#endif

#include "src/base/platform/platform.h"
#include "src/base/template-utils.h"

namespace v8 {
namespace platform {
namespace tracing {

PerfettoSharedMemory::PerfettoSharedMemory(size_t size) : size_(size) {
  // We need page-aligned memory. Some perfetto internals rely on that for
  // madvise()-ing unused memory.
  // TODO(956543): Find a cross-platform solution.
#if !PERFETTO_BUILDFLAG(PERFETTO_OS_WIN)
  start_ = memalign(sysconf(_SC_PAGESIZE), size);
#else
  UNREACHABLE();
#endif
}

std::unique_ptr<::perfetto::SharedMemory>
PerfettoSharedMemoryFactory::CreateSharedMemory(size_t size) {
  return base::make_unique<PerfettoSharedMemory>(size);
}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
