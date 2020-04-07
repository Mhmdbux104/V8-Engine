// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_H_
#define V8_HEAP_CPPGC_HEAP_H_

#include <deque>
#include <memory>
#include <vector>

#include "include/cppgc/gc-info.h"
#include "include/cppgc/heap.h"
#include "src/base/platform/platform.h"
#include "src/heap/cppgc/heap-object-header.h"

namespace cppgc {
namespace internal {

class Stack;

// The NoAllocationScope class is used in debug mode to catch unwanted
// allocations. E.g. allocations during GC.
class NoAllocationScope;

class V8_EXPORT_PRIVATE Heap final : public cppgc::Heap {
 public:
  struct GCConfig {
    enum class StackState : uint8_t {
      kEmpty,
      kNonEmpty,
    };

    static GCConfig Default() { return {StackState::kNonEmpty}; }

    StackState stack_state = StackState::kNonEmpty;
  };

  static Heap* From(cppgc::Heap* heap) { return static_cast<Heap*>(heap); }

  Heap();
  ~Heap() final = default;

  inline void* Allocate(size_t size, GCInfoIndex index);

  void CollectGarbage(GCConfig config = GCConfig::Default());

  void RegisterPrefinalizer(PreFinalizer prefinalzier);

 private:
  void InvokePreFinalizers();

  bool IsAllocationAllowed() { return no_allocation_count_ == 0; }

  // Checks that the current thread is the thread that created the heap.
  bool CheckThread();

  std::unique_ptr<Stack> stack_;
  std::vector<HeapObjectHeader*> objects_;

  // Pre-finalizers are called in the reverse order in which they are
  // registered by the constructors (including constructors of Mixin objects)
  // for an object, by processing the ordered_pre_finalizers_ back-to-front.
  std::deque<PreFinalizer> ordered_pre_finalizers_;

  size_t no_allocation_count_ = 0;

  int creation_thread_id_;

  friend class NoAllocationScope;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_H_
