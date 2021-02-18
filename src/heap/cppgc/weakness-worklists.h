// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_WEAKNESS_WORKLISTS_H_
#define V8_HEAP_CPPGC_WEAKNESS_WORKLISTS_H_

#include "include/cppgc/visitor.h"
#include "src/heap/base/worklist.h"

namespace cppgc {
namespace internal {

class WeaknessWorklists {
 public:
  struct WeakCallbackItem {
    WeakCallback callback;
    const void* parameter;
  };

  using WeakCallbackWorklist =
      heap::base::Worklist<WeakCallbackItem, 64 /* local entries */>;

  WeakCallbackWorklist* weak_callback_worklist() {
    return &weak_callback_worklist_;
  }

  void ClearForTesting();

 private:
  WeakCallbackWorklist weak_callback_worklist_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_WEAKNESS_WORKLISTS_H_
