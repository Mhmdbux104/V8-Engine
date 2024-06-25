// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/handles/maybe-handles.h"
#include "src/objects/js-disposable-stack-inl.h"
#include "src/objects/js-disposable-stack.h"
#include "src/objects/js-promise.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

BUILTIN(AsyncDisposableStackOnFulfilled) {
  HandleScope scope(isolate);

  Handle<JSDisposableStack> stack = Handle<JSDisposableStack>(
      Cast<JSDisposableStack>(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kStack)),
      isolate);
  MaybeHandle<Object> maybe_error = MaybeHandle<Object>(
      Cast<Object>(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kError)),
      isolate);

  JSDisposableStack::DisposeResources(isolate, stack, maybe_error);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(AsyncDisposableStackOnRejected) {
  HandleScope scope(isolate);

  Handle<JSDisposableStack> stack = Handle<JSDisposableStack>(
      Cast<JSDisposableStack>(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kStack)),
      isolate);
  MaybeHandle<Object> maybe_error = MaybeHandle<Object>(
      Cast<Object>(isolate->context()->get(
          JSDisposableStack::AsyncDisposableStackContextSlots::kError)),
      isolate);

  DCHECK(isolate->has_exception());
  Handle<Object> current_error(isolate->exception(), isolate);
  isolate->clear_internal_exception();
  Handle<Object> existing_error;

  //   i. If completion is a throw completion, then
  if (maybe_error.ToHandle(&existing_error)) {
    //    1. Set result to result.[[Value]].
    //    2. Let suppressed be completion.[[Value]].
    //    3. Let error be a newly created SuppressedError object.
    //    4. Perform CreateNonEnumerableDataPropertyOrThrow(error, "error",
    //    result).
    //    5. Perform CreateNonEnumerableDataPropertyOrThrow(error,
    //    "suppressed", suppressed).
    //    6. Set completion to ThrowCompletion(error).
    maybe_error = isolate->factory()->NewSuppressedErrorAtDisposal(
        isolate, current_error, existing_error);
  } else {
    //   ii. Else,
    //    1. Set completion to result.
    maybe_error = current_error;
  }

  JSDisposableStack::DisposeResources(isolate, stack, maybe_error);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(AsyncDisposeFromSyncDispose) {
  HandleScope scope(isolate);

  Handle<JSFunction> sync_method = Handle<JSFunction>(
      Cast<JSFunction>(isolate->context()->get(
          JSDisposableStack::AsyncDisposeFromSyncDisposeContextSlots::kMethod)),
      isolate);

  Handle<JSPromise> promise = isolate->factory()->NewJSPromise();
  MaybeHandle<Object> result = Execution::Call(
      isolate, sync_method, ReadOnlyRoots(isolate).undefined_value_handle(), 0,
      nullptr);
  Handle<Object> result_handle;

  if (result.ToHandle(&result_handle)) {
    if (result.is_null()) {
      JSPromise::Reject(promise, result_handle);
    } else {
      auto resolve_result = JSPromise::Resolve(promise, result_handle);
      USE(resolve_result);
    }
  }
  return *promise;
}

}  // namespace internal
}  // namespace v8
