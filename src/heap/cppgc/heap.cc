// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap.h"

#include <memory>

#include "include/cppgc/macros.h"
#include "include/cppgc/type-traits.h"
#include "src/base/platform/platform.h"
#include "src/heap/cppgc/heap-object-header-inl.h"
#include "src/heap/cppgc/heap-page.h"
#include "src/heap/cppgc/stack.h"

namespace cppgc {

Heap* Heap::current_heap_ = nullptr;

std::unique_ptr<Heap> Heap::Create() {
  std::unique_ptr<Heap> heap = std::make_unique<internal::Heap>();
  current_heap_ = heap.get();
  return heap;
}

// static
bool Heap::IsHeapObjectAliveImpl(const void* object) {
  return internal::HeapObjectHeader::FromPayload(object).IsMarked();
}

void Heap::RegisterPrefinalizer(PreFinalizer prefinalzier) {
  internal::Heap::From(this)->RegisterPrefinalizer(prefinalzier);
}

bool Heap::PreFinalizer::operator==(const PreFinalizer& other) {
  return (object_ == other.object_) && (callback_ == other.callback_);
}
namespace internal {

namespace {

constexpr bool NeedsConservativeStackScan(Heap::GCConfig config) {
  return config.stack_state == Heap::GCConfig::StackState::kNonEmpty;
}

}  // namespace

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
      allocator_(std::make_unique<BasicAllocator>(this)),
      prefinalizer_handler_(std::make_unique<PreFinalizerHandler>(this)) {}

Heap::~Heap() {
  for (HeapObjectHeader* header : objects_) {
    header->Finalize();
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
      it = objects_.erase(it);
    }
  }
}

Heap::NoGCScope::NoGCScope(Heap* heap) : heap_(heap) { heap_->no_gc_scope_++; }

Heap::NoGCScope::~NoGCScope() { heap_->no_gc_scope_--; }

Heap::NoAllocationScope::NoAllocationScope(Heap* heap) : heap_(heap) {
  heap_->no_allocation_scope_++;
}
Heap::NoAllocationScope::~NoAllocationScope() { heap_->no_allocation_scope_--; }

Heap::BasicAllocator::BasicAllocator(Heap* heap) : heap_(heap) {}

Heap::BasicAllocator::~BasicAllocator() {
  for (auto* page : used_pages_) {
    NormalPage::Destroy(page);
  }
}

void Heap::BasicAllocator::GetNewPage() {
  auto* page = NormalPage::Create(heap_);
  CHECK(page);
  used_pages_.push_back(page);
  current_ = page->PayloadStart();
  limit_ = page->PayloadEnd();
}
void Heap::RegisterPrefinalizer(PreFinalizer prefinalizer) {
  prefinalizer_handler_->RegisterPrefinalizer(prefinalizer);
}

void Heap::InvokePreFinalizers() {
  prefinalizer_handler_->InvokePreFinalizers();
}

Heap::PreFinalizerHandler::PreFinalizerHandler(Heap* heap)
    : heap_(heap)
#ifdef DEBUG
      ,
      creation_thread_id_(v8::base::OS::GetCurrentThreadId())
#endif
{
}

void Heap::PreFinalizerHandler::RegisterPrefinalizer(
    PreFinalizer prefinalizer) {
  DCHECK(CheckThread());
  DCHECK_EQ(ordered_pre_finalizers_.end(),
            std::find(ordered_pre_finalizers_.begin(),
                      ordered_pre_finalizers_.end(), prefinalizer));
  ordered_pre_finalizers_.push_back(prefinalizer);
}

void Heap::PreFinalizerHandler::InvokePreFinalizers() {
  DCHECK(CheckThread());

  // Pre finalizers are forbidden from allocating objects
  NoAllocationScope no_allocation_scope(heap_);

  for (auto rit = ordered_pre_finalizers_.rbegin();
       rit != ordered_pre_finalizers_.rend(); ++rit) {
    PreFinalizer& prefinalizer = *rit;
    if ((prefinalizer.callback_)(prefinalizer.object_))
      prefinalizer.object_ = nullptr;
  }

  ordered_pre_finalizers_.erase(
      std::remove_if(ordered_pre_finalizers_.begin(),
                     ordered_pre_finalizers_.end(),
                     [](PreFinalizer& pf) { return !pf.object_; }),
      ordered_pre_finalizers_.end());
  ordered_pre_finalizers_.shrink_to_fit();
}

bool Heap::PreFinalizerHandler::CheckThread() {
#ifdef DEBUG
  return creation_thread_id_ == v8::base::OS::GetCurrentThreadId();
#else
  return true;
#endif
}

}  // namespace internal
}  // namespace cppgc
