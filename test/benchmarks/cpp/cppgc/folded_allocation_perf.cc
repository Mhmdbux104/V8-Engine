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

struct TwoWords : GarbageCollected<TwoWords> {
  TwoWords(size_t a, size_t b) : a(a), b(b) {}
  void Trace(Visitor*) const {}

  size_t a, b;
};

BENCHMARK_F(FoldAllocate, Unfolded2)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 1, 2));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 3, 4));
  }
  st.SetBytesProcessed(st.iterations() * 2 * sizeof(TwoWords));
}

BENCHMARK_F(FoldAllocate, Folded2)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(
        cppgc::MakeGarbageCollectedFolded<TwoWords, TwoWords>(
            heap().GetAllocationHandle(), std::forward_as_tuple(1, 2),
            std::forward_as_tuple(3, 4)));
  }
  st.SetBytesProcessed(st.iterations() * 2 * sizeof(TwoWords));
}

BENCHMARK_F(FoldAllocate, Unfolded4)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 1, 2));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 3, 4));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 5, 6));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 7, 8));
  }
  st.SetBytesProcessed(st.iterations() * 4 * sizeof(TwoWords));
}

BENCHMARK_F(FoldAllocate, Folded4)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(
        cppgc::MakeGarbageCollectedFolded<TwoWords, TwoWords, TwoWords,
                                          TwoWords>(
            heap().GetAllocationHandle(), std::forward_as_tuple(1, 2),
            std::forward_as_tuple(3, 4), std::forward_as_tuple(5, 6),
            std::forward_as_tuple(7, 8)));
  }
  st.SetBytesProcessed(st.iterations() * 4 * sizeof(TwoWords));
}

BENCHMARK_F(FoldAllocate, Unfolded8)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 1, 2));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 3, 4));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 5, 6));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 7, 8));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 9, 10));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 11, 12));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 13, 14));
    benchmark::DoNotOptimize(cppgc::MakeGarbageCollected<TwoWords>(
        heap().GetAllocationHandle(), 15, 16));
  }
  st.SetBytesProcessed(st.iterations() * 8 * sizeof(TwoWords));
}

BENCHMARK_F(FoldAllocate, Folded8)(benchmark::State& st) {
  subtle::NoGarbageCollectionScope no_gc(*Heap::From(&heap()));
  for (auto _ : st) {
    USE(_);
    benchmark::DoNotOptimize(
        cppgc::MakeGarbageCollectedFolded<TwoWords, TwoWords, TwoWords,
                                          TwoWords, TwoWords, TwoWords,
                                          TwoWords, TwoWords>(
            heap().GetAllocationHandle(), std::forward_as_tuple(1, 2),
            std::forward_as_tuple(3, 4), std::forward_as_tuple(5, 6),
            std::forward_as_tuple(7, 8), std::forward_as_tuple(9, 10),
            std::forward_as_tuple(11, 12), std::forward_as_tuple(13, 14),
            std::forward_as_tuple(15, 16)));
  }
  st.SetBytesProcessed(st.iterations() * 8 * sizeof(TwoWords));
}

}  // namespace
}  // namespace internal
}  // namespace cppgc
