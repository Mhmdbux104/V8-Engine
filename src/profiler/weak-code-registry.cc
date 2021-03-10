// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/profiler/weak-code-registry.h"

#include "src/handles/global-handles.h"
#include "src/objects/instance-type-inl.h"

namespace v8 {
namespace internal {

namespace {

void Untrack(CodeEntry* entry) {
  if (Address* heap_object_location = entry->heap_object_location()) {
    GlobalHandles::Destroy(heap_object_location);
    entry->set_heap_object_location(nullptr);
  }
}

void OnCodeDeleted(const WeakCallbackInfo<void>& weak_data) {
  CodeEntry* entry = reinterpret_cast<CodeEntry*>(weak_data.GetParameter());
  Untrack(entry);
}

}  // namespace

WeakCodeRegistry::~WeakCodeRegistry() { Clear(); }

void WeakCodeRegistry::Track(CodeEntry* entry, Handle<AbstractCode> code) {
  DCHECK(!entry->heap_object_location());
  DisallowGarbageCollection no_gc;
  Handle<AbstractCode> handle = isolate_->global_handles()->Create(*code);
  GlobalHandles::MakeWeak(handle.location(), static_cast<void*>(entry),
                          OnCodeDeleted, v8::WeakCallbackType::kParameter);
  entry->set_heap_object_location(handle.location());
  entries_.push_back(entry);
}

void WeakCodeRegistry::Sweep(WeakCodeRegistry::Listener* listener) {
  std::vector<CodeEntry*> alive_entries;
  for (CodeEntry* entry : entries_) {
    // Mark the CodeEntry as being deleted on the heap if either:
    // 1. The heap object location was nulled, indicating the object was freed.
    // 2. The heap object refers to an UncompiledData object, indicating its
    //    bytecode has been flushed. FIXME
    if (!entry->heap_object_location()) {
      if (listener) {
        listener->OnHeapObjectDeletion(entry);
      }
    } else {
      alive_entries.push_back(entry);
    }
  }
  entries_ = std::move(alive_entries);
}

void WeakCodeRegistry::Clear() {
  for (CodeEntry* entry : entries_) {
    Untrack(entry);
  }
  entries_.clear();
}

}  // namespace internal
}  // namespace v8
