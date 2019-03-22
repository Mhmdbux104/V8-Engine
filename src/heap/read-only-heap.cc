// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/read-only-heap.h"

#include <cstring>

#include "src/base/once.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap-write-barrier-inl.h"
#include "src/heap/spaces.h"
#include "src/snapshot/read-only-deserializer.h"

namespace v8 {
namespace internal {

#ifdef V8_SHARED_RO_HEAP
V8_DECLARE_ONCE(setup_ro_heap_once);
ReadOnlyHeap* shared_ro_heap = nullptr;
#endif

// static
void ReadOnlyHeap::SetUp(Isolate* isolate, ReadOnlyDeserializer* des) {
  printf("Setting up read-only heap. Isolate: %p, Des: %p\n", isolate, des);
#ifdef V8_SHARED_RO_HEAP
  // Make sure we aren't reusing read-only heap when not deserializing.
  DCHECK_IMPLIES(shared_ro_heap != nullptr,
                 shared_ro_heap->deserializing_ && des != nullptr);

  void* isolate_ro_roots = reinterpret_cast<void*>(
      isolate->roots_table().read_only_roots_begin().address());
  base::CallOnce(&setup_ro_heap_once, [isolate, des, isolate_ro_roots]() {
    shared_ro_heap = Init(isolate, des);
    if (des != nullptr) {
      std::memcpy(shared_ro_heap->read_only_roots_, isolate_ro_roots,
                  kEntriesCount * sizeof(Address));
    }
  });

  isolate->heap()->SetUpFromReadOnlyHeap(shared_ro_heap);
  if (des != nullptr) {
    std::memcpy(isolate_ro_roots, shared_ro_heap->read_only_roots_,
                kEntriesCount * sizeof(Address));
  }
#else
  Init(isolate, des);
#endif  // V8_SHARED_RO_HEAP
}

void ReadOnlyHeap::OnCreateHeapObjectsComplete() {
  DCHECK(!deserializing_);
  Seal();
}

// static
ReadOnlyHeap* ReadOnlyHeap::Init(Isolate* isolate, ReadOnlyDeserializer* des) {
  auto* ro_heap = new ReadOnlyHeap(new ReadOnlySpace(isolate->heap()));
  isolate->heap()->SetUpFromReadOnlyHeap(ro_heap);
  if (des != nullptr) {
    des->DeserializeInto(isolate);
    ro_heap->deserializing_ = true;
    ro_heap->Seal();
  }
  return ro_heap;
}

void ReadOnlyHeap::Seal() {
#ifdef V8_SHARED_RO_HEAP
  const bool kForget = deserializing_;
#else
  const bool kForget = false;
#endif
  printf("Sealing read-only heap. Forget: %d\n", kForget);
  read_only_space_->MarkAsReadOnly(kForget);
}

void ReadOnlyHeap::OnHeapTearDown() {
#ifndef V8_SHARED_RO_HEAP
  delete read_only_space_;
  delete this;
#else
  if (!deserializing_) {
    delete read_only_space_;
    delete this;
    shared_ro_heap = nullptr;
  }
#endif
}

// static
void ReadOnlyHeap::ClearSharedHeapForTest() {
#ifdef V8_SHARED_RO_HEAP
  DCHECK_NOT_NULL(shared_ro_heap);
  // TODO(goszczycki): Just leak read-only space for now. The paged-space heap
  // is null so there is nice way to do this.
  delete shared_ro_heap;
  shared_ro_heap = nullptr;
  setup_ro_heap_once = 0;
#endif
}

// static
bool ReadOnlyHeap::Contains(Object object) {
  return Page::FromAddress(object.ptr())->owner()->identity() == RO_SPACE;
}

// static
ReadOnlyRoots ReadOnlyHeap::GetReadOnlyRoots(HeapObject object) {
#ifdef V8_SHARED_RO_HEAP
  // This fails if the call is from the initial read-only deserializer, before
  // we have a shared read-only heap, or we are in mksnapshot and the roots are
  // still being created.
  if (shared_ro_heap != nullptr && shared_ro_heap->deserializing_) {
    return ReadOnlyRoots(shared_ro_heap->read_only_roots_);
  }
  return ReadOnlyRoots(GetHeapFromWritableObject(object));
#else
  return ReadOnlyRoots(GetHeapFromWritableObject(object));
#endif
}

}  // namespace internal
}  // namespace v8
