// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_HEAP_CONTROLLER_H_
#define V8_HEAP_HEAP_CONTROLLER_H_

#include <cstddef>
#include "src/heap/heap.h"
#include "src/utils/allocation.h"
#include "testing/gtest/include/gtest/gtest_prod.h"  // nogncheck

namespace v8 {
namespace internal {

struct V8HeapTrait {
  static double DefaultGrowingFactor();
  static double GCSpeed(const GCTracer* tracer);
  static double MutatorSpeed(const GCTracer* tracer);
  static size_t HeapSize(const Heap* heap);
  static size_t MinHeapSize(const Heap* heap);
  static size_t MaxHeapSize(const Heap* heap);
};

struct GlobalMemoryTrait {
  static double DefaultGrowingFactor();
  static double GCSpeed(const GCTracer* tracer);
  static double MutatorSpeed(const GCTracer* tracer);
  static size_t HeapSize(const Heap* heap);
  static size_t MinHeapSize(const Heap* heap);
  static size_t MaxHeapSize(const Heap* heap);
};

class V8_EXPORT_PRIVATE MemoryController {
 public:
  // Parameters that influence the allocation limit.
  struct Parameters {
    double min_growing_factor;
    double max_growing_factor;
    double default_growing_factor;
    double target_mutator_utilization;
    double gc_speed;
    double mutator_speed;
    size_t heap_size;
    size_t min_heap_size;
    size_t max_heap_size;
    size_t growing_step;
  };

  template <typename Traits>
  static Parameters ComputeParameters(Heap* heap);

  MemoryController(const Parameters& params, const char* name, Heap* heap);

  size_t AllocationLimit(double growing_factor);
  double GrowingFactor();

 private:
  double ComputeGrowingFactor();

  const Parameters params_;

  // These are used only for logging with --trace-gc-verbose.
  const char* name_;
  Heap* heap_;

  FRIEND_TEST(MemoryControllerTest, HeapGrowingFactor);
  FRIEND_TEST(MemoryControllerTest, MaxHeapGrowingFactor);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_HEAP_CONTROLLER_H_
