// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

BUILTIN(IsPromise) {
  HandleScope scope(isolate);

  Handle<Object> object = args.atOrUndefined(isolate, 1);
  if (object->IsSmi()) {
    return isolate->heap()->false_value();
  }

  return HeapObject::cast(*object)->IsJSPromise()
             ? isolate->heap()->true_value()
             : isolate->heap()->false_value();
}

}  // namespace internal
}  // namespace v8
