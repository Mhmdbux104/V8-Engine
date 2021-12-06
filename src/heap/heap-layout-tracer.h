// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_HEAP_LAYOUT_TRACER_H_
#define V8_HEAP_HEAP_LAYOUT_TRACER_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {

class Heap;
class BasicMemoryChunk;

class HeapLayoutTracer : AllStatic {
 public:
  static void PrintHeapLayoutBeforeGC(std::ostream& os, Heap* heap,
                                      GarbageCollector collector);
  static void PrintHeapLayoutAfterGC(std::ostream& os, Heap* heap,
                                     GarbageCollector collector);

 private:
  static void PrintBasicMemoryChunk(std::ostream& os, BasicMemoryChunk* chunk,
                                    const char* owner_name);
  static void PrintHeapLayout(std::ostream& os, Heap* heap);
};
}  // namespace internal
}  // namespace v8
#endif  // V8_HEAP_HEAP_LAYOUT_TRACER_H_
