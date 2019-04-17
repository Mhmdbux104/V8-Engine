// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_TRACING_PERFETTO_SHARED_MEMORY_H_
#define V8_LIBPLATFORM_TRACING_PERFETTO_SHARED_MEMORY_H_

#ifdef V8_USE_PERFETTO
#include "perfetto/tracing/core/shared_memory.h"
#endif  // V8_USE_PERFETTO

namespace v8 {
namespace platform {
namespace tracing {

// Perfetto requires a shared memory implementation for multi-process embedders
// but V8 is single process. We implement it here simply with valloc/free.
class PerfettoSharedMemory : public ::perfetto::SharedMemory {
 public:
  explicit PerfettoSharedMemory(size_t size);

  ~PerfettoSharedMemory() override { free(start_); }

  void* start() const override { return start_; }
  size_t size() const override { return size_; }

 private:
  void* start_;
  size_t size_;
};

class PerfettoSharedMemoryFactory : public ::perfetto::SharedMemory::Factory {
 public:
  ~PerfettoSharedMemoryFactory() override = default;
  std::unique_ptr<::perfetto::SharedMemory> CreateSharedMemory(
      size_t size) override;
};

}  // namespace tracing
}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_TRACING_PERFETTO_SHARED_MEMORY_H_
