// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_GROWING_H_
#define V8_HEAP_CPPGC_HEAP_GROWING_H_

#include "include/cppgc/heap.h"

namespace cppgc {

class Platform;

namespace internal {

class GarbageCollector;
class StatsCollector;

class HeapGrowing final {
 public:
  HeapGrowing(GarbageCollector*, StatsCollector*, cppgc::Platform*,
              cppgc::Heap::ResourceConstraints, cppgc::Heap::StackSupport);
  ~HeapGrowing();

  HeapGrowing(const HeapGrowing&) = delete;
  HeapGrowing& operator=(const HeapGrowing&) = delete;

 private:
  class HeapGrowingImpl;
  std::unique_ptr<HeapGrowingImpl> impl_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_GROWING_H_
