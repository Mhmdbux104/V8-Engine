// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/codegen/compiler.h"
#include "src/logging/counters.h"
#include "src/objects/js-async-context-inl.h"
#include "src/objects/ordered-hash-table.h"

namespace v8 {
namespace internal {

BUILTIN(AsyncContextPrototypeRun) {
  HandleScope scope(isolate);

  Handle<Object> receiver = args.receiver();
  Handle<Object> value = args.atOrUndefined(isolate, 1);
  Handle<Object> target = args.atOrUndefined(isolate, 2);

  Factory* factory = isolate->factory();

  if (!receiver->IsJSAsyncContext()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kIncompatibleMethodReceiver));
  }
  Handle<JSAsyncContext> async_context = Handle<JSAsyncContext>::cast(receiver);

  if (!target->IsCallable()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kNotCallable, target));
  }
  Handle<JSFunction> target_fun = Handle<JSFunction>::cast(target);

  Handle<NativeContext> context = isolate->native_context();

  Handle<HeapObject> snapshot =
      Handle<HeapObject>(context->async_context_store(), isolate);
  Handle<OrderedHashMap> async_context_store = factory->NewOrderedHashMap();
  if (!snapshot->IsUndefined()) {
    Handle<OrderedHashMap> snapshot_map =
        Handle<OrderedHashMap>::cast(snapshot);
    async_context_store->CopyElements(isolate, 0, *snapshot_map, 0,
                                      snapshot_map->length(),
                                      WriteBarrierMode::SKIP_WRITE_BARRIER);
  }
  OrderedHashMap::Add(isolate, async_context_store, async_context, value);
  context->set_async_context_store(*async_context_store);

  Handle<Object> result;
  if (!Execution::Call(isolate, target_fun,
                       isolate->factory()->undefined_value(), 0, nullptr)
           .ToHandle(&result)) {
    DCHECK((isolate)->has_pending_exception());
    context->set_async_context_store(*snapshot);
    return ReadOnlyRoots(isolate).exception();
  }

  context->set_async_context_store(*snapshot);
  return *result;
}

BUILTIN(AsyncContextPrototypeGetValue) {
  HandleScope scope(isolate);
  Handle<Object> receiver = args.receiver();

  if (!receiver->IsJSAsyncContext()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kIncompatibleMethodReceiver));
  }
  Handle<JSAsyncContext> async_context = Handle<JSAsyncContext>::cast(receiver);
  Handle<NativeContext> context = isolate->native_context();

  Handle<Object> snapshot =
      Handle<Object>(context->async_context_store(), isolate);
  if (snapshot->IsUndefined()) {
    return ReadOnlyRoots(isolate).undefined_value();
  }

  Handle<OrderedHashMap> async_context_store =
      Handle<OrderedHashMap>::cast(snapshot);
  InternalIndex found = async_context_store->FindEntry(isolate, *async_context);
  if (found.is_not_found()) {
    return ReadOnlyRoots(isolate).undefined_value();
  }

  return async_context_store->ValueAt(found);
}

}  // namespace internal
}  // namespace v8
