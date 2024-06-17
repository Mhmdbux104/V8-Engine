// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/handles/maybe-handles.h"
#include "src/objects/js-disposable-stack-inl.h"
#include "src/objects/js-disposable-stack.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

BUILTIN(AsyncDisposableStackOnFulfilled) {
  HandleScope scope(isolate);

  Handle<JSDisposableStack> stack = Handle<JSDisposableStack>(
      JSDisposableStack::cast(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kStack)),
      isolate);
  MaybeHandle<Object> maybe_error = MaybeHandle<Object>(
      Object::cast(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kError)),
      isolate);

  JSDisposableStack::DisposeResources(isolate, stack, maybe_error);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(AsyncDisposableStackOnRejected) {
  HandleScope scope(isolate);

  Handle<JSDisposableStack> stack = Handle<JSDisposableStack>(
      JSDisposableStack::cast(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kStack)),
      isolate);
  MaybeHandle<Object> maybe_error = MaybeHandle<Object>(
      Object::cast(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kError)),
      isolate);

  JSDisposableStack::DisposeResources(isolate, stack, maybe_error);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(AsyncDisposeFromSyncDispose) {
  HandleScope scope(isolate);
  Handle<Object> sync_dispose_method = args.at(1);

  Handle<JSPromise> promise = isolate->factory()->NewJSPromise();
  MaybeHandle<Object> result = Execution::Call(
      isolate, sync_dispose_method,
      ReadOnlyRoots(isolate).undefined_value_handle(), 0, nullptr);
  Handle<Object> result_handle;

  if (result.ToHandle(&result_handle)) {
    if (result.is_null()) {
      JSPromise::Reject(promise, result_handle);
    } else {
      Handle<JSFunction> promise_function = isolate->promise_function();

      Handle<Object> argv[] = {result_handle};

      Handle<Object> resolve_result =
          Execution::CallBuiltin(isolate, isolate->promise_resolve(),
                                 promise_function, arraysize(argv), argv)
              .ToHandleChecked();
      promise = Cast<JSPromise>(resolve_result);
    }
  }

  return *promise;
}

}  // namespace internal
}  // namespace v8
