// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/object-poisoner.h"

#include "include/cppgc/internal/persistent-node.h"
#include "include/cppgc/persistent.h"
#include "src/heap/cppgc/heap-base.h"
#include "src/heap/cppgc/page-memory.h"
#include "src/heap/cppgc/process-heap.h"

namespace cppgc {
namespace internal {

#ifdef V8_USE_ADDRESS_SANITIZER

void UnpoisonCrossThreadPersistentSlots(HeapBase& target_heap) {
  HeapRegistry::ForEachHeap([&target_heap](HeapBase* registered_heap) {
    registered_heap->GetStrongCrossThreadPersistentRegion().ForEachNode(
        [&target_heap](PersistentNode& node) {
          if (!node.IsUsed()) return;

          if (target_heap.page_backend()->Lookup(
                  reinterpret_cast<Address>(node.owner()))) {
            ASAN_UNPOISON_MEMORY_REGION(node.owner(), sizeof(PersistentBase));
          }
        });
  });
}

#endif  // V8_USE_ADDRESS_SANITIZER

}  // namespace internal
}  // namespace cppgc
