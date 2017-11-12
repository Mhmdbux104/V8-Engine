// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_ARRAY_BUFFER_COLLECTOR_H_
#define V8_HEAP_ARRAY_BUFFER_COLLECTOR_H_

#include <vector>

#include "src/base/platform/mutex.h"

namespace v8 {
namespace internal {

struct ArrayBufferAllocation;
class Heap;

class ArrayBufferCollector {
 public:
  explicit ArrayBufferCollector(Heap* heap) : heap_(heap) {}

  void SetUp() {}
  void TearDown();

  // These allocations will begin to be freed once FreeAllocations() is called,
  // or on TearDown.
  void FreeInBackground(std::vector<ArrayBufferAllocation>* allocations);

  // Begin freeing the allocations added through FreeInBackground. Also called
  // by TearDown.
  void FreeAllocations();

 private:
  Heap* heap_;
  base::Mutex allocations_mutex_;
  std::vector<std::vector<ArrayBufferAllocation>*> allocations_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_ARRAY_BUFFER_COLLECTOR_H_
