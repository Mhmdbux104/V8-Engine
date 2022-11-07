// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/init/setup-isolate.h"

#include "src/base/logging.h"

namespace v8 {
namespace internal {

void SetupIsolateDelegate::SetupBuiltins(Isolate* isolate, bool compile) {
  FATAL("Builtin compilation supported only in mksnapshot");
}

bool SetupIsolateDelegate::SetupHeap(Heap* heap) {
  FATAL("Heap setup supported only in mksnapshot");
}

}  // namespace internal
}  // namespace v8
