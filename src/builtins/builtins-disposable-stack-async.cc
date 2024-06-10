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

}  // namespace internal
}  // namespace v8
