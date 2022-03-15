// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_JS_UNIFIED_HEAP_MARKING_STATE_H_
#define V8_HEAP_CPPGC_JS_UNIFIED_HEAP_MARKING_STATE_H_

#include "include/v8-cppgc.h"
#include "src/base/optional.h"
#include "src/heap/marking-worklist.h"

namespace v8 {

namespace internal {

class Heap;

class UnifiedHeapMarkingState final {
 public:
  explicit UnifiedHeapMarkingState(Heap*, MarkingWorklists::Local*);

  UnifiedHeapMarkingState(const UnifiedHeapMarkingState&) = delete;
  UnifiedHeapMarkingState& operator=(const UnifiedHeapMarkingState&) = delete;

  void UpdateWorklists(Heap*, MarkingWorklists::Local*);

  void MarkAndPush(const TracedReferenceBase&);

 private:
  Heap* heap_ = nullptr;
  MarkingWorklists::Local* local_marking_worklist_ = nullptr;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_CPPGC_JS_UNIFIED_HEAP_MARKING_STATE_H_
