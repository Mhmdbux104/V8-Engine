// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap.h"

#include <memory>

#include "include/cppgc/macros.h"
#include "include/cppgc/type-traits.h"
#include "src/base/platform/platform.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/stack.h"

namespace cppgc {

Heap* Heap::current_heap_ = nullptr;

std::unique_ptr<Heap> Heap::Create() {
  std::unique_ptr<Heap> heap = std::make_unique<internal::Heap>();
  current_heap_ = heap.get();
  return heap;
}

// static
bool Heap::IsHeapObjectAliveImpl(const void* address) {
  return internal::HeapObjectHeader::FromPayload(address).IsMarked();
}

void Heap::RegisterPrefinalizer(PreFinalizer prefinalzier) {
  internal::Heap::From(this)->RegisterPrefinalizer(prefinalzier);
}

namespace internal {

namespace {

constexpr bool NeedsConservativeStackScan(Heap::GCConfig config) {
  return config.stack_state == Heap::GCConfig::StackState::kNonEmpty;
}

}  // namespace

class NoAllocationScope final {
  STACK_ALLOCATED();

 public:
  explicit NoAllocationScope(Heap* heap) : heap_(heap) {
    heap_->no_allocation_scope_++;
  }
  ~NoAllocationScope() { heap_->no_allocation_scope_--; }

 private:
  Heap* const heap_;

  DISALLOW_COPY_AND_ASSIGN(NoAllocationScope);
};

// TODO(chromium:1056170): Replace with fast stack scanning once
// object are allocated actual arenas/spaces.
class StackMarker final : public StackVisitor {
 public:
  explicit StackMarker(const std::vector<HeapObjectHeader*>& objects)
      : objects_(objects) {}

  void VisitPointer(const void* address) final {
    for (auto* header : objects_) {
      if (address >= header->Payload() &&
          address < (header + header->GetSize())) {
        header->TryMarkAtomic();
      }
    }
  }

 private:
  const std::vector<HeapObjectHeader*>& objects_;
};

Heap::Heap()
    : stack_(std::make_unique<Stack>(v8::base::Stack::GetStackStart())),
      creation_thread_id_(v8::base::OS::GetCurrentThreadId()) {}

Heap::~Heap() {
  for (HeapObjectHeader* header : objects_) {
    header->Finalize();
    free(header);
  }
}

void Heap::CollectGarbage(GCConfig config) {
  // No GC calls when in NoGCScope.
  CHECK(!in_no_gc_scope());

  // TODO(chromium:1056170): Replace with proper mark-sweep algorithm.
  // "Marking".
  if (NeedsConservativeStackScan(config)) {
    StackMarker marker(objects_);
    stack_->IteratePointers(&marker);
  }
  // "Sweeping and finalization".
  InvokePreFinalizers();
  for (auto it = objects_.begin(); it != objects_.end();) {
    HeapObjectHeader* header = *it;
    if (header->IsMarked()) {
      header->Unmark();
      ++it;
    } else {
      header->Finalize();
      free(header);
      it = objects_.erase(it);
    }
  }
}

Heap::NoGCScope::NoGCScope(Heap* heap) : heap_(heap) { heap_->no_gc_scope_++; }

Heap::NoGCScope::~NoGCScope() { heap_->no_gc_scope_--; }

void Heap::RegisterPrefinalizer(PreFinalizer prefinalzier) {
  DCHECK(CheckThread());
  DCHECK(std::find(ordered_pre_finalizers_.begin(),
                   ordered_pre_finalizers_.end(),
                   prefinalzier) == ordered_pre_finalizers_.end());
  ordered_pre_finalizers_.push_back(prefinalzier);
}

void Heap::InvokePreFinalizers() {
  DCHECK(CheckThread());

  // Pre finalizers are forbidden from allocating objects
  NoAllocationScope no_allocation_scope(this);

  // Call the prefinalizers in the opposite order to their registration.
  //
  // Deque does not support modification during iteration, so
  // copy items first.
  //
  // The prefinalizer callback wrapper returns |true| when its associated
  // object is unreachable garbage and the prefinalizer callback has run.
  // The registered prefinalizer entry must then be removed and deleted.
  std::deque<PreFinalizer> remaining_ordered_pre_finalizers;
  for (auto rit = ordered_pre_finalizers_.rbegin();
       rit != ordered_pre_finalizers_.rend(); ++rit) {
    const PreFinalizer& pre_finalizer = *rit;
    if (!(pre_finalizer.second)(pre_finalizer.first))
      remaining_ordered_pre_finalizers.push_front(pre_finalizer);
  }

  ordered_pre_finalizers_ = std::move(remaining_ordered_pre_finalizers);
}

bool Heap::CheckThread() {
  return creation_thread_id_ == v8::base::OS::GetCurrentThreadId();
}

}  // namespace internal
}  // namespace cppgc
