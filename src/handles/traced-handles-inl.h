// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HANDLES_TRACED_HANDLES_INL_H_
#define V8_HANDLES_TRACED_HANDLES_INL_H_

#include "src/handles/traced-handles.h"
#include "src/heap/heap-write-barrier-inl.h"

namespace v8::internal {

bool TracedHandles::IsCppGCHostOld(CppHeap& cpp_heap, Address host) const {
  DCHECK(host);
  DCHECK(cpp_heap.generational_gc_supported());
  auto* host_ptr = reinterpret_cast<void*>(host);
  auto* page = cppgc::internal::BasePage::FromInnerAddress(&cpp_heap, host_ptr);
  // TracedReference may be created on stack, in which case assume it's young
  // and doesn't need to be remembered, since it'll anyway be scanned.
  return page && !page->ObjectHeaderFromInnerAddress(host_ptr).IsYoung();
}

CppHeap* TracedHandles::GetCppHeapIfUnifiedYoungGC(Isolate* isolate) const {
  // TODO(v8:13475) Consider removing this check when unified-young-gen becomes
  // default.
  if (!v8_flags.cppgc_young_generation) return nullptr;
  auto* cpp_heap = CppHeap::From(isolate->heap()->cpp_heap());
  if (cpp_heap && cpp_heap->generational_gc_supported()) return cpp_heap;
  return nullptr;
}

bool TracedHandles::NeedsToBeRemembered(
    Tagged<Object> object, TracedNode* node, Address* slot,
    GlobalHandleStoreMode store_mode) const {
  DCHECK(!node->has_old_host());
  if (store_mode == GlobalHandleStoreMode::kInitializingStore) {
    // Don't record initializing stores.
    return false;
  }
  if (is_marking_) {
    // If marking is in progress, the marking barrier will be issued later.
    return false;
  }
  auto* cpp_heap = GetCppHeapIfUnifiedYoungGC(isolate_);
  if (!cpp_heap) return false;

  if (!ObjectInYoungGeneration(object)) return false;
  return IsCppGCHostOld(*cpp_heap, reinterpret_cast<Address>(slot));
}

// Publishes all internal state to be consumed by other threads.
Handle<Object> TracedNode::Publish(Tagged<Object> object, bool is_young_value,
                                   bool markbit_value,
                                   bool has_old_host_value) {
  DCHECK(!is_in_use());
  DCHECK(!is_young());
  DCHECK(!is_weak());
  DCHECK(!markbit());

  constexpr uint8_t kStartFlags = IsInUse::encode(true);
  uint8_t new_flags = kStartFlags;
  new_flags = IsYoung::update(new_flags, is_young_value);
  new_flags = Markbit::update(new_flags, markbit_value);
  new_flags = HasOldHost::update(new_flags, has_old_host_value);

  set_class_id(0);
  flags_ = new_flags;

  DCHECK(is_in_use());
  DCHECK(!is_weak());
  DCHECK_EQ(is_young(), is_young_value);
  DCHECK_EQ(markbit(), markbit_value);
  DCHECK_EQ(has_old_host(), has_old_host_value);

  reinterpret_cast<std::atomic<Address>*>(&object_)->store(
      object.ptr(), std::memory_order_release);
  return Handle<Object>(&object_);
}

TracedNode* TracedNodeBlock::AllocateNode() {
  DCHECK(!IsFull());
  DCHECK_NE(first_free_node_, kInvalidFreeListNodeIndex);
  auto* node = at(first_free_node_);
  first_free_node_ = node->next_free();
  used_++;
  DCHECK(!node->is_in_use());
  return node;
}

std::pair<TracedNode*, TracedNodeBlock*> TracedHandles::AllocateNode() {
  if (V8_UNLIKELY(usable_blocks_.empty())) {
    RefillUsableNodeBlocks();
  }
  TracedNodeBlock* block = usable_blocks_.Front();
  auto* node = block->AllocateNode();
  if (V8_UNLIKELY(block->IsFull())) {
    usable_blocks_.Remove(block);
  }
  used_nodes_++;
  return {node, block};
}

Handle<Object> TracedHandles::Create(Address value, Address* slot,
                                     GlobalHandleStoreMode store_mode) {
  Tagged<Object> object(value);
  auto [node, block] = AllocateNode();
  const bool is_young = ObjectInYoungGeneration(object);
  if (is_young) {
    if (block->IncrementYoungNodes()) {
      DCHECK(!young_blocks_.ContainsSlow(block));
      young_blocks_.Add(block);
    }
  }

  const bool has_old_host = NeedsToBeRemembered(object, node, slot, store_mode);
  // We need black allocation for assigning stores when marking is on, as
  // objects containing TracedReference may already be marked and thus not be
  // visited by the GC anymore.
  const bool needs_black_allocation =
      is_marking_ && store_mode != GlobalHandleStoreMode::kInitializingStore;
  if (V8_UNLIKELY(needs_black_allocation)) {
    WriteBarrier::MarkingFromGlobalHandle(object);
  }
  return node->Publish(object, is_young, needs_black_allocation, has_old_host);
}

}  // namespace v8::internal

#endif  // V8_HANDLES_TRACED_HANDLES_INL_H_
