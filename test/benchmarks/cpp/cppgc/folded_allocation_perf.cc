// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/heap-consistency.h"
#include "src/base/macros.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/heap.h"
#include "test/benchmarks/cpp/cppgc/benchmark_utils.h"
#include "third_party/google_benchmark/src/include/benchmark/benchmark.h"

namespace cppgc {
namespace internal {
namespace {

using FoldAllocate = testing::BenchmarkWithHeap;

struct FourWords : GarbageCollected<FourWords> {
  // noinline to simulate non-trivial work.
  V8_NOINLINE FourWords(size_t a, size_t b, size_t c, size_t d);
  void Trace(Visitor*) const {}

  size_t a, b, c, d;
};

FourWords::FourWords(size_t a, size_t b, size_t c, size_t d)
    : a(a), b(b), c(c), d(d) {}

BENCHMARK_F(FoldAllocate, Unfolded2)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 1, 2, 3, 4));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 5, 6, 7, 8));
  }
  st.SetBytesProcessed(st.iterations() * 2 * sizeof(FourWords));
}

BENCHMARK_F(FoldAllocate, Folded2)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(
        cppgc::MakeGarbageCollectedFolded<FourWords, FourWords>(
            heap().GetAllocationHandle(), std::forward_as_tuple(1, 2, 3, 4),
            std::forward_as_tuple(5, 6, 7, 8)));
  }
  st.SetBytesProcessed(st.iterations() * 2 * sizeof(FourWords));
}

BENCHMARK_F(FoldAllocate, Unfolded4)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 1, 2, 3, 4));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 5, 6, 7, 8));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 9, 10, 11, 12));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 13, 14, 15, 16));
  }
  st.SetBytesProcessed(st.iterations() * 4 * sizeof(FourWords));
}

BENCHMARK_F(FoldAllocate, Folded4)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollectedFolded<
                             FourWords, FourWords, FourWords, FourWords>(
        heap().GetAllocationHandle(), std::forward_as_tuple(1, 2, 3, 4),
        std::forward_as_tuple(5, 6, 7, 8), std::forward_as_tuple(9, 10, 11, 12),
        std::forward_as_tuple(13, 14, 15, 16)));
  }
  st.SetBytesProcessed(st.iterations() * 4 * sizeof(FourWords));
}

BENCHMARK_F(FoldAllocate, Unfolded8)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 1, 2, 3, 4));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 5, 6, 7, 8));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 9, 10, 11, 12));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 13, 14, 15, 16));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 17, 18, 19, 20));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 21, 22, 23, 24));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 25, 26, 27, 28));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<FourWords>(
        heap().GetAllocationHandle(), 29, 30, 31, 32));
  }
  st.SetBytesProcessed(st.iterations() * 8 * sizeof(FourWords));
}

BENCHMARK_F(FoldAllocate, Folded8)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollectedFolded<
                             FourWords, FourWords, FourWords, FourWords,
                             FourWords, FourWords, FourWords, FourWords>(
        heap().GetAllocationHandle(), std::forward_as_tuple(1, 2, 3, 4),
        std::forward_as_tuple(5, 6, 7, 8), std::forward_as_tuple(9, 10, 11, 12),
        std::forward_as_tuple(13, 14, 15, 16),
        std::forward_as_tuple(17, 18, 19, 20),
        std::forward_as_tuple(21, 22, 23, 24),
        std::forward_as_tuple(25, 26, 27, 28),
        std::forward_as_tuple(29, 30, 31, 32)));
  }
  st.SetBytesProcessed(st.iterations() * 8 * sizeof(FourWords));
}

}  // namespace
}  // namespace internal
}  // namespace cppgc
