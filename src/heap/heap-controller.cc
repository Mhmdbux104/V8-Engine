// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/heap-controller.h"

#include "src/execution/isolate-inl.h"
#include "src/heap/spaces.h"

namespace v8 {
namespace internal {

size_t MemoryController::AllocationLimit(double growing_factor) {
  const uint64_t limit =
      Max(static_cast<uint64_t>(params_.heap_size * growing_factor),
          static_cast<uint64_t>(params_.heap_size) + params_.growing_step);
  const uint64_t halfway_to_the_max =
      (static_cast<uint64_t>(params_.heap_size) + params_.max_heap_size) / 2;
  const size_t result = static_cast<size_t>(
      Max(Min(limit, halfway_to_the_max), params_.min_heap_size));

  if (FLAG_trace_gc_verbose) {
    double effective_factor = result * 1.0 / params_.heap_size;
    Isolate::FromHeap(heap_)->PrintWithTimestamp(
        "[%s] limit_kb=%zu size_kb=%zu effective_factor=%.2f (factor=%.2f) "
        "step_kb=%zu min_size_kb=%zu max_size_kb=%zu\n",
        name_, result / KB, params_.heap_size / KB, effective_factor,
        growing_factor, params_.growing_step / KB, params_.min_heap_size / KB,
        params_.max_heap_size / KB);
  }
  return result;
}

// Given GC speed in bytes per ms, the allocation throughput in bytes per ms
// (mutator speed), this function returns the heap growing factor that will
// achieve the target_mutator_utilization_ if the GC speed and the mutator speed
// remain the same until the next GC.
//
// For a fixed time-frame T = TM + TG, the mutator utilization is the ratio
// TM / (TM + TG), where TM is the time spent in the mutator and TG is the
// time spent in the garbage collector.
//
// Let MU be target_mutator_utilization_, the desired mutator utilization for
// the time-frame from the end of the current GC to the end of the next GC.
// Based on the MU we can compute the heap growing factor F as
//
// F = R * (1 - MU) / (R * (1 - MU) - MU), where R = gc_speed / mutator_speed.
//
// This formula can be derived as follows.
//
// F = Limit / Live by definition, where the Limit is the allocation limit,
// and the Live is size of live objects.
// Let’s assume that we already know the Limit. Then:
//   TG = Limit / gc_speed
//   TM = (TM + TG) * MU, by definition of MU.
//   TM = TG * MU / (1 - MU)
//   TM = Limit *  MU / (gc_speed * (1 - MU))
// On the other hand, if the allocation throughput remains constant:
//   Limit = Live + TM * allocation_throughput = Live + TM * mutator_speed
// Solving it for TM, we get
//   TM = (Limit - Live) / mutator_speed
// Combining the two equation for TM:
//   (Limit - Live) / mutator_speed = Limit * MU / (gc_speed * (1 - MU))
//   (Limit - Live) = Limit * MU * mutator_speed / (gc_speed * (1 - MU))
// substitute R = gc_speed / mutator_speed
//   (Limit - Live) = Limit * MU  / (R * (1 - MU))
// substitute F = Limit / Live
//   F - 1 = F * MU  / (R * (1 - MU))
//   F - F * MU / (R * (1 - MU)) = 1
//   F * (1 - MU / (R * (1 - MU))) = 1
//   F * (R * (1 - MU) - MU) / (R * (1 - MU)) = 1
//   F = R * (1 - MU) / (R * (1 - MU) - MU)
double MemoryController::ComputeGrowingFactor() {
  if (params_.gc_speed == 0 || params_.mutator_speed == 0)
    return params_.default_growing_factor;

  const double speed_ratio = params_.gc_speed / params_.mutator_speed;

  const double a = speed_ratio * (1 - params_.target_mutator_utilization);
  const double b = speed_ratio * (1 - params_.target_mutator_utilization) -
                   params_.target_mutator_utilization;

  // The factor is a / b, but we need to check for small b first.
  return (a < b * params_.max_growing_factor) ? a / b
                                              : params_.max_growing_factor;
}

double MemoryController::GrowingFactor() {
  const double computed_factor = ComputeGrowingFactor();
  const double factor = Max(Min(computed_factor, params_.max_growing_factor),
                            params_.max_growing_factor);
  if (FLAG_trace_gc_verbose) {
    Isolate::FromHeap(heap_)->PrintWithTimestamp(
        "[%s] factor=%.2f (min=%.2f, computed=%.2f, max=%.2f) "
        "target_mu=%.3f speed_ratio=%.f (gc_kbs=%.f / mutator_kbs=%.f) ",
        name_, factor, params_.min_growing_factor, computed_factor,
        params_.max_growing_factor, params_.target_mutator_utilization,
        params_.gc_speed / params_.mutator_speed, params_.gc_speed / KB,
        params_.mutator_speed / KB);
  }
  return factor;
}

namespace {
double MinGrowingFactor() {
  const double kMinGrowingFactor = 1.1;
  double factor = kMinGrowingFactor;
  if (FLAG_heap_growing_percent) {
    factor = 1.0 + FLAG_heap_growing_percent / 100.0;
  }
  return factor;
}

double MaxGrowingFactor(size_t max_heap_size) {
  const double kMinSmallFactor = 1.3;
  const double kMaxSmallFactor = 2.0;
  const double kHighFactor = 4.0;
  const size_t kLowMaxSize = 128u * Heap::kPointerMultiplier * MB;
  const size_t kHighMaxSize = 1024u * Heap::kPointerMultiplier * MB;

  // If we are on a device with lots of memory, we allow a high heap growing
  // factor.
  if (max_heap_size >= kLowMaxSize) {
    return kHighFactor;
  }

  size_t max_size = Max(max_heap_size, kLowMaxSize);

  DCHECK_GE(max_size, kLowMaxSize);
  DCHECK_LT(max_size, kHighMaxSize);

  // On smaller devices we linearly scale the factor: (X-A)/(B-A)*(D-C)+C
  return (max_size - kLowMaxSize) * (kMaxSmallFactor - kMinSmallFactor) /
             (kHighMaxSize - kLowMaxSize) +
         kMinSmallFactor;
}

double MaxGrowingFactor(size_t max_heap_size,
                        Heap::HeapGrowingMode growing_mode) {
  const double kConservativeGrowingFactor = 1.3;
  double factor = MaxGrowingFactor(max_heap_size);
  switch (growing_mode) {
    case Heap::HeapGrowingMode::kConservative:
    case Heap::HeapGrowingMode::kSlow:
      factor = Min(factor, kConservativeGrowingFactor);
      break;
    case Heap::HeapGrowingMode::kMinimal:
      factor = MinGrowingFactor();
      break;
    case Heap::HeapGrowingMode::kDefault:
      break;
  }
  if (FLAG_heap_growing_percent) {
    factor = 1.0 + FLAG_heap_growing_percent / 100.0;
  }
  return factor;
}

size_t GrowingStep(Heap::HeapGrowingMode growing_mode) {
  const size_t kRegularAllocationLimitGrowingStep = 8;
  const size_t kLowMemoryAllocationLimitGrowingStep = 2;
  size_t limit = (Page::kPageSize > MB ? Page::kPageSize : MB);
  return limit * (growing_mode == Heap::HeapGrowingMode::kConservative
                      ? kLowMemoryAllocationLimitGrowingStep
                      : kRegularAllocationLimitGrowingStep);
}
}  // anonymous namespace

template <typename Trait>
MemoryController::Parameters MemoryController::ComputeParameters(Heap* heap) {
  Heap::HeapGrowingMode growing_mode = heap->CurrentHeapGrowingMode();
  Parameters params;
  params.min_growing_factor = MinGrowingFactor();
  params.max_growing_factor =
      MaxGrowingFactor(Trait::MaxHeapSize(), growing_mode);
  params.default_growing_factor = Trait::DefaultGrowingFactor();
  params.target_mutator_utilization = 0.97;
  params.gc_speed = Trait::GCSpeed(heap->tracer());
  params.mutator_speed = Trait::MutatorSpeed(heap->tracer());
  params.heap_size = Trait::HeapSize(heap);
  params.min_heap_size = Trait::MinHeapSize(heap);
  params.max_heap_size = Trait::MaxHeapSize(heap);
  params.growing_step =
      heap->new_space()->Capacity() + GrowingStep(growing_mode);
  return params;
}

template MemoryController::Parameters
MemoryController::ComputeParameters<V8HeapTrait>(Heap* heap);
template MemoryController::Parameters
MemoryController::ComputeParameters<GlobalMemoryTrait>(Heap* heap);

double V8HeapTrait::DefaultGrowingFactor() {
  return MaxGrowingFactor(MaxHeapSize());
}

double V8HeapTrait::GCSpeed(GCTracer* tracer) {
  return tracer->CombinedMarkCompactSpeedInBytesPerMillisecond();
}

double V8HeapTrait::MutatorSpeed(GCTracer* tracer) {
  return tracer
      ->CurrentOldGenerationAllocationThroughputInBytesPerMillisecond();
}

double V8HeapTrait::HeapSize(Heap* heap) {
  return heap->OldGenerationSizeOfObjects();
}

double V8HeapTrait::MinHeapSize(Heap* heap) {
  return heap->min_old_generation_size_;
}

double V8HeapTrait::MaxHeapSize(Heap* heap) {
  return heap->max_old_generation_size_;
}

double GlobalMemoryTrait::DefaultGrowingFactor() { return MinGrowingFactor(); }

double GlobalMemoryTrait::GCSpeed(GCTracer* tracer) {
  return tracer->EmbedderSpeedInBytesPerMillisecond()();
}

double GlobalMemoryTrait::MutatorSpeed(GCTracer* tracer) {
  return tracer->CurrentEmbedderAllocationThroughputInBytesPerMillisecond();
}

double GlobalMemoryTrait::HeapSize(Heap* heap) {
  return heap->GlobalSizeOfObjects()();
}

double V8HeapTrait::MinHeapSize(Heap* heap) {
  return heap->min_global_memory_size_;
}

double V8HeapTrait::MaxHeapSize(Heap* heap) {
  return heap->max_global_memory_size_;
}

}  // namespace internal
}  // namespace v8
