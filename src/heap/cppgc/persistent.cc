// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/persistent.h"

#include "include/cppgc/internal/accessors.h"
#include "src/heap/cppgc/heap.h"

namespace cppgc {
namespace internal {

PersistentRegion& StrongPersistentPolicy::GetPersistentRegion(void* object) {
  auto* heap = Heap::From(GetHeapFromPayload(object));
  return heap->GetStrongPersistentRegion();
}

PersistentRegion& WeakPersistentPolicy::GetPersistentRegion(void* object) {
  auto* heap = Heap::From(GetHeapFromPayload(object));
  return heap->GetWeakPersistentRegion();
}

}  // namespace internal
}  // namespace cppgc
