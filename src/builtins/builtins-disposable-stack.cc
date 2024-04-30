// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/ast/ast.h"
#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"

namespace v8 {
namespace internal {

// https://arai-a.github.io/ecma262-compare/?pr=3000&id=sec-disposablestack
BUILTIN(DisposableStackConstructor) {
  const char* const kMethodName = "DisposableStack";
  HandleScope scope(isolate);

  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (IsUndefined(*args.new_target(), isolate)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  kMethodName)));
  }

  // 2. Let disposableStack be ? OrdinaryCreateFromConstructor(NewTarget,
  // "%DisposableStack.prototype%", « [[DisposableState]], [[DisposeCapability]]
  // »).
  // 3. Set disposableStack.[[DisposableState]] to pending.
  // 4. Set disposableStack.[[DisposeCapability]] to NewDisposeCapability().
  // 5. Return disposableStack.
  return *isolate->factory()->NewJSDisposableStack();
}

BUILTIN(DisposableStackUse) {
  const char* const kMethodName = "DisposableStack";
  HandleScope scope(isolate);

  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (IsUndefined(*args.new_target(), isolate)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  kMethodName)));
  }

  // 2. Let disposableStack be ? OrdinaryCreateFromConstructor(NewTarget,
  // "%DisposableStack.prototype%", « [[DisposableState]], [[DisposeCapability]]
  // »).
  // 3. Set disposableStack.[[DisposableState]] to pending.
  // 4. Set disposableStack.[[DisposeCapability]] to NewDisposeCapability().
  // 5. Return disposableStack.
  return *isolate->factory()->NewJSDisposableStack();
}

// transitioning javascript builtin DisposableStackUse(
//     js-implicit context: NativeContext, receiver: JSAny)(value: JSAny): JSAny
//     {
//   const methodName: constexpr string = 'DisposableStack.prototype.use';
//   // 1. Let disposableStack be the this value.
//   // 2. Perform ? RequireInternalSlot(disposableStack, [[DisposableState]]).
//   const disposableStack =
//       Cast<JSDisposableStack>(receiver) otherwise ThrowTypeError(
//           MessageTemplate::kIncompatibleMethodReceiver, methodName,
//           receiver);

//   // 3. If disposableStack.[[DisposableState]] is disposed, throw a
//   // ReferenceError exception.
//   if (SmiTag<DisposableStackState>(disposableStack.status.state) ==
//       SmiTag<DisposableStackState>(DisposableStackState::kDisposed)) {
//     ThrowReferenceError(MessageTemplate::kDisposableStackIsDisposed);
//   }

//   // 4. Perform ?
//   AddDisposableResource(disposableStack.[[DisposeCapability]],
//   // value, sync-dispose).
//   // 5. Return value.
//   return runtime::AddDisposableValue(disposableStack, value);
// }

}  // namespace internal
}  // namespace v8
