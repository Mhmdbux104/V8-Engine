// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MARKING_H_
#define V8_HEAP_CPPGC_MARKING_H_

#include "include/cppgc/trace-trait.h"
#include "src/heap/cppgc/globals.h"
#include "src/heap/cppgc/marker.h"

namespace cppgc {
namespace internal {

// C++ marking implementation.
class Marking {
 public:
  inline Marking(HeapBase& heap, GlobalMarking::MarkingWorklist*,
                 GlobalMarking::NotFullyConstructedWorklist*,
                 GlobalMarking::WeakCallbackWorklist*, int);

  Marking(const Marking&) = delete;
  Marking& operator=(const Marking&) = delete;

  inline void MarkAndPush(const void*, TraceDescriptor);
  inline void MarkAndPush(HeapObjectHeader&, TraceDescriptor);
  inline void MarkAndPush(HeapObjectHeader&);

  inline bool MarkNoPush(HeapObjectHeader&);

  inline void DynamicallyMarkAddress(ConstAddress);

  inline void RegisterWeakReferenceIfNeeded(const void*, TraceDescriptor,
                                            WeakCallback, const void*);
  inline void RegisterWeakCallback(WeakCallback, const void*);
  inline void InvokeWeakRootsCallbackIfNeeded(const void*, TraceDescriptor,
                                              WeakCallback, const void*);

  inline void AccountMarkedBytes(const HeapObjectHeader&);
  size_t marked_bytes() const { return marked_bytes_; }

 private:
#ifdef DEBUG
  HeapBase& heap_;
#endif  // DEBUG

  GlobalMarking::MarkingWorklist::View marking_worklist_;
  GlobalMarking::NotFullyConstructedWorklist::View
      not_fully_constructed_worklist_;
  GlobalMarking::WeakCallbackWorklist::View weak_callback_worklist_;

  size_t marked_bytes_ = 0;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MARKING_H_
