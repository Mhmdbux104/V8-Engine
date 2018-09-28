// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/objects/js-weak-refs-inl.h"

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
  factory->set_cells(Smi::kZero);
  factory->set_cleared_cells(Smi::kZero);
  return *factory;
}

BUILTIN(WeakFactoryMakeCell) {
  HandleScope scope(isolate);
  Handle<JSFunction> target = args.target();

  Handle<Object> factory_object = args.atOrUndefined(isolate, 0);
  // FIXME(marja): what if that's not a JSWeakFactory?
  Handle<JSWeakFactory> factory = Handle<JSWeakFactory>::cast(factory_object);
  factory->Print();

  Handle<Object> object = args.atOrUndefined(isolate, 1);
  // TODO(marja): if the type is not an object, throw TypeError. Add a test for
  // this too. Ditto for SameValue(target, holdings).
  Handle<JSObject> js_object = Handle<JSObject>::cast(object);

  // TODO(marja): Realms.

  // TODO(marja): (spec) Does this do KeepDuringJob? (Hopefully not.)

  Handle<Map> weak_cell_map(target->native_context()->js_weak_cell_map(),
                            isolate);

  // Allocate the JSWeakCell object in the old space, because otherwise its
  // in-place weak reference will be treated as strong.
  Handle<JSWeakCell> weak_cell =
      Handle<JSWeakCell>::cast(isolate->factory()->NewJSObjectFromMap(
          weak_cell_map, TENURED, Handle<AllocationSite>::null()));
  weak_cell->set_factory(*factory);
  weak_cell->set_object(*js_object);
  weak_cell->set_prev(Smi::kZero);
  weak_cell->set_next(factory->cells());
  factory->set_cells(*weak_cell);
  return *weak_cell;
}

}  // namespace internal
}  // namespace v8
