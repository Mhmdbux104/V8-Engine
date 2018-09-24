// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-weak-refs.h"

// #include "src/builtins/builtins.h"
// #include "src/conversions.h"
// #include "src/counters.h"
// #include "src/objects-inl.h"

namespace v8 {
namespace internal {


BUILTIN(WeakFactoryConstructor) {
  HandleScope scope(isolate);
  Handle<JSFunction> target = args.target();
  if (args.new_target()->IsUndefined(isolate)) {  // [[Call]]
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              handle(target->shared()->Name(), isolate)));
  }
  // [[Construct]]
  Handle<JSReceiver> new_target = Handle<JSReceiver>::cast(args.new_target());
  printf("new_target is\n");
  new_target->Print();
  printf("\nthat was it\n");

  Handle<Object> cleanup = args.atOrUndefined(isolate, 1);
  printf("Cleanup is\n");
  cleanup->Print();
  printf("\nthat was it\n");
  // FIXME: if it's not a function...
  return *isolate->factory()->NewJSWeakFactory(cleanup);
}


}  // namespace internal
}  // namespace v8
