// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// https://tc39.es/proposal-source-phase-imports/#sec-get-%abstractmodulesource%25.prototype.@@tostringtag
BUILTIN(AbstractModuleSourceToStringTag) {
  // 1. Let O be the this value.
  Handle<Object> receiver = args.receiver();

  // 2. If O is not an Object, return undefined.
  if (IsJSReceiver(*receiver)) {
    return *isolate->factory()->undefined_value();
  }
  // 3. Let sourceNameResult be Completion(HostGetModuleSourceName(O)).
  // 4. If sourceNameResult is an abrupt completion, return undefined.
  Handle<String> source_name;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, source_name,
      isolate->RunHostGetModuleSourceNameCallback(Cast<JSReceiver>(receiver)),
      *isolate->factory()->undefined_value());

  // 5. Let name be ! sourceNameResult.
  // 6. Assert: name is a String.
  // 7. Return name.
  return *source_name;
}

}  // namespace internal
}  // namespace v8
