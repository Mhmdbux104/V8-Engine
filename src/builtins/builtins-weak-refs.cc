// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-weak-refs-inl.h"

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
  Handle<Object> cleanup = args.atOrUndefined(isolate, 1);

  Handle<JSObject> result;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, result,
      JSObject::New(target, new_target, Handle<AllocationSite>::null()));

  // TODO(marja): (spec) here we could return an error if cleanup is not a
  // function, if the spec said so.
  Handle<JSWeakFactory> factory = Handle<JSWeakFactory>::cast(result);
  factory->set_cleanup(*cleanup);
  return *factory;
}

BUILTIN(WeakFactoryMakeCell) {
  Handle<JSObject> target = args.target();
  target->Print();

  Handle<Object> arg = args.atOrUndefined(isolate, 0);
  arg->Print();
  // FIXME: what if that's not a JSWeakFactory?

  // FIXME: how to set up the prototype correctly here?
  return nullptr;
}

}  // namespace internal
}  // namespace v8
