// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap.h"
#include "src/heap/cppgc/heap-object-header.h"

namespace cppgc {

Heap* Heap::Create() { return new internal::Heap(); }

namespace internal {

Heap::Heap() : cppgc::Heap(ConstructorKey{}) {}

void Heap::CollectGarbage() {
  for (HeapObjectHeader* header : objects_) {
    header->Finalize();
    free(header);
  }
  objects_.clear();
}

}  // namespace internal
}  // namespace cppgc
