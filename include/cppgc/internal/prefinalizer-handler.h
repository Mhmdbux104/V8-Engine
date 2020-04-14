// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_PREFINALIZER_HANDLER_H_
#define INCLUDE_CPPGC_INTERNAL_PREFINALIZER_HANDLER_H_

#include "include/cppgc/heap.h"
#include "include/cppgc/liveness-broker.h"

namespace cppgc {

class V8_EXPORT PreFinalizerHandler final {
 private:
  using PreFinalizerCallback = bool (*)(const LivenessBroker&, void*);

 public:
  struct PreFinalizer {
    void* object_;
    PreFinalizerCallback callback_;

    bool operator==(const PreFinalizer& other);
  };

  static void RegisterPrefinalizer(Heap* heap, PreFinalizer prefinalzier);
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_PREFINALIZER_HANDLER_H_
