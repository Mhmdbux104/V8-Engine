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
  Handle<Object> source_name =
      isolate->RunHostGetModuleSourceNameCallback(Cast<JSReceiver>(receiver));
  // No need to check for exception, the source_name is either a string or
  // undefined.
  // 4. If sourceNameResult is an abrupt completion, return undefined.
  // 5. Let name be ! sourceNameResult.
  // 6. Assert: name is a String.
  if (!IsString(*source_name)) {
    return *isolate->factory()->undefined_value();
  }

  // 7. Return name.
  return *source_name;
}

}  // namespace internal
}  // namespace v8
