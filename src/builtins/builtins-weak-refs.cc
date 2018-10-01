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
  factory->set_cells(ReadOnlyRoots(isolate).undefined_value());
  factory->set_cleared_cells(ReadOnlyRoots(isolate).undefined_value());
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
  weak_cell->set_prev(ReadOnlyRoots(isolate).undefined_value());
  weak_cell->set_next(factory->cells());
  factory->set_cells(*weak_cell);
  return *weak_cell;
}

BUILTIN(WeakFactoryCleanupIteratorNext) {
  HandleScope scope(isolate);
  Handle<JSObject> iterator =
      Handle<JSObject>::cast(args.atOrUndefined(isolate, 0));
  // FIXME: add a test which tests that the iterator is as expected (prototype
  // etc).
  iterator->Print();
  Handle<JSWeakFactory> weak_factory =
      Handle<JSWeakFactory>::cast(JSReceiver::GetDataProperty(
          iterator, isolate->factory()
                        ->js_weak_factory_cleanup_iterator_factory_symbol()));
  weak_factory->Print();

  // Get and remove the first cleared JSWeakCell from the cleared_cells list.
  Handle<Object> weak_cell_object =
      handle(weak_factory->cleared_cells(), isolate);
  if (weak_cell_object->IsJSWeakCell()) {
    Handle<JSWeakCell> weak_cell = Handle<JSWeakCell>::cast(weak_cell_object);
    DCHECK(weak_cell->prev()->IsUndefined(isolate));
    weak_factory->set_cleared_cells(weak_cell->next());
    if (weak_factory->cleared_cells()->IsJSWeakCell()) {
      Handle<JSWeakCell> cleared_cells_head =
          handle(JSWeakCell::cast(weak_factory->cleared_cells()), isolate);
      DCHECK_EQ(cleared_cells_head->prev(), *weak_cell);
      cleared_cells_head->set_prev(ReadOnlyRoots(isolate).undefined_value());
    } else {
      DCHECK(weak_factory->cleared_cells()->IsUndefined(isolate));
    }
    weak_cell->set_next(ReadOnlyRoots(isolate).undefined_value());
  } else {
    DCHECK(weak_cell_object->IsUndefined(isolate));
  }
  DCHECK(weak_factory->cleared_cells()->IsJSWeakCell() ||
         weak_factory->cleared_cells()->IsUndefined(isolate));
  bool done = weak_factory->cleared_cells()->IsUndefined(isolate);

  return *isolate->factory()->NewJSIteratorResult(weak_cell_object, done);
}

}  // namespace internal
}  // namespace v8
