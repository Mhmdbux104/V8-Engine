// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// https://tc39.es/proposal-source-phase-imports/#sec-get-%abstractmodulesource%25.prototype.@@tostringtag
BUILTIN(AbstractModuleSourceToStringTag) {
  HandleScope scope(isolate);
  // 1. Let O be the this value.
  Handle<Object> receiver = args.receiver();

  // 2. If O is not an Object, return undefined.
  if (!IsJSReceiver(*receiver)) {
    return *isolate->factory()->undefined_value();
  }
  // 3. Let sourceNameResult be Completion(HostGetModuleSourceName(O)).
  MaybeHandle<String> source_name =
      isolate->RunHostGetModuleSourceNameCallback(Cast<JSReceiver>(receiver));
  // 4. If sourceNameResult is an abrupt completion, return undefined.
  if (source_name.is_null()) {
    // Host hook is not implemented yet and no exception was thrown.
    DCHECK(!isolate->has_exception());
    return *isolate->factory()->undefined_value();
  }

  // 5. Let name be ! sourceNameResult.
  // 6. Assert: name is a String.
  // 7. Return name.
  return *source_name.ToHandleChecked();
}

}  // namespace internal
}  // namespace v8
