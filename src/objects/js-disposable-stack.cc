// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-disposable-stack.h"

#include "include/v8-maybe.h"
#include "src/base/logging.h"
#include "src/execution/isolate.h"
#include "src/handles/handles.h"
#include "src/handles/maybe-handles.h"
#include "src/heap/factory.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/heap-object.h"
#include "src/objects/js-disposable-stack-inl.h"
#include "src/objects/js-function.h"
#include "src/objects/js-promise.h"
#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

Handle<JSPromise> JSDisposableStack::DisposeResourcesAwaitPoint(
    Isolate* isolate, DirectHandle<JSDisposableStack> disposable_stack,
    int length, MaybeHandle<Object> result, MaybeHandle<Object> maybe_error) {
  disposable_stack->set_length(length);
  Handle<JSPromise> promise = isolate->factory()->NewJSPromise();

  Handle<Object> result_handle;
  Handle<Object> existing_error;

  if (result.ToHandle(&result_handle)) {
    //  b. If result is a throw completion, then
    if (result.is_null()) {
      DCHECK(isolate->has_exception());
      Handle<Object> current_error(isolate->exception(), isolate);
      isolate->clear_internal_exception();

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
        JSPromise::Reject(promise, result_handle);

      } else {
        //   ii. Else,
        //    1. Set completion to result.
        maybe_error = current_error;
        JSPromise::Reject(
            promise,
            result_handle);  // we have to reject the promise here anyway to be
                             // able to call the next round.
      }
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

  Handle<Context> async_disposable_stack_context =
      isolate->factory()->NewBuiltinContext(
          isolate->native_context(),
          AsyncDisposableStackContextSlots::kContextLength);
  async_disposable_stack_context->set(AsyncDisposableStackContextSlots::kStack,
                                      *disposable_stack);

  if (maybe_error.ToHandle(&existing_error)) {
    async_disposable_stack_context->set(
        AsyncDisposableStackContextSlots::kError, *existing_error);
  } else {
    async_disposable_stack_context->set(
        AsyncDisposableStackContextSlots::kError,
        ReadOnlyRoots(isolate).the_hole_value());
  }

  Handle<JSFunction> on_fulfilled =
      Factory::JSFunctionBuilder{
          isolate,
          isolate->factory()->async_disposable_stack_on_fulfilled_shared_fun(),
          async_disposable_stack_context}
          .Build();

  Handle<JSFunction> on_rejected =
      Factory::JSFunctionBuilder{
          isolate,
          isolate->factory()->async_disposable_stack_on_rejected_shared_fun(),
          async_disposable_stack_context}
          .Build();

  Handle<Object> argv[] = {on_fulfilled, on_rejected};

  Handle<Object> then_result =
      Execution::CallBuiltin(isolate, isolate->promise_then(), promise,
                             arraysize(argv), argv)
          .ToHandleChecked();
  return Cast<JSPromise>(then_result);
}

// https://arai-a.github.io/ecma262-compare/?pr=3000&id=sec-disposeresources
MaybeHandle<Object> JSDisposableStack::DisposeResources(
    Isolate* isolate, DirectHandle<JSDisposableStack> disposable_stack,
    MaybeHandle<Object> maybe_original_error) {
  DCHECK(!IsUndefined(disposable_stack->stack()));
  // Maybe move this check where we call this method.
  // DCHECK_NE(disposable_stack->state(), DisposableStackState::kDisposed);

  DirectHandle<FixedArray> stack(disposable_stack->stack(), isolate);

  int length = disposable_stack->length();

  MaybeHandle<Object> result;
  MaybeHandle<Object> maybe_error = maybe_original_error;
  Handle<Object> existing_error;
  Handle<JSPromise> promise =
      isolate->factory()
          ->NewJSPromise();  // Don't need this promise all the time

  // 1. For each element resource of
  // disposeCapability.[[DisposableResourceStack]], in reverse list order, do
  while (length > 0) {
    Tagged<Object> stack_type = stack->get(--length);

    Tagged<Object> tagged_method = stack->get(--length);
    Handle<Object> method(tagged_method, isolate);

    Tagged<Object> tagged_value = stack->get(--length);
    Handle<Object> value(tagged_value, isolate);

    Handle<Object> argv[] = {value};

    //  a. Let result be Completion(Dispose(resource.[[ResourceValue]],
    //  resource.[[Hint]], resource.[[DisposeMethod]])).
    auto stack_type_case = static_cast<int>(Cast<Smi>(stack_type).value());
    DisposeMethodCallType call_type = CallTypeBit::decode(stack_type_case);
    DisposeMethodHint hint = HintBit::decode(stack_type_case);

    if (call_type == DisposeMethodCallType::kValueIsReceiver &&
        hint == DisposeMethodHint::kSyncDispose) {
      result = Execution::Call(isolate, method, value, 0, nullptr);
    } else if (call_type == DisposeMethodCallType::kValueIsArgument &&
               hint == DisposeMethodHint::kSyncDispose) {
      result = Execution::Call(isolate, method,
                               ReadOnlyRoots(isolate).undefined_value_handle(),
                               1, argv);
    } else if (call_type == DisposeMethodCallType::kValueIsReceiver &&
               hint == DisposeMethodHint::kAsyncDispose) {
      result = Execution::Call(isolate, method, value, 0, nullptr);
      promise = DisposeResourcesAwaitPoint(isolate, disposable_stack, length,
                                           result, maybe_error);

    } else if (call_type == DisposeMethodCallType::kValueIsArgument &&
               hint == DisposeMethodHint::kAsyncDispose) {
      result = Execution::Call(isolate, method,
                               ReadOnlyRoots(isolate).undefined_value_handle(),
                               1, argv);
      promise = DisposeResourcesAwaitPoint(isolate, disposable_stack, length,
                                           result, maybe_error);
    }

    //  b. If result is a throw completion, then
    if (result.is_null() && hint == DisposeMethodHint::kSyncDispose) {
      DCHECK(isolate->has_exception());
      Handle<Object> current_error(isolate->exception(), isolate);
      isolate->clear_internal_exception();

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
    }
  }

  // 2. NOTE: After disposeCapability has been disposed, it will never be used
  // again. The contents of disposeCapability.[[DisposableResourceStack]] can be
  // discarded in implementations, such as by garbage collection, at this point.
  // 3. Set disposeCapability.[[DisposableResourceStack]] to a new empty List.
  disposable_stack->set_stack(ReadOnlyRoots(isolate).empty_fixed_array());
  disposable_stack->set_length(0);
  disposable_stack->set_state(DisposableStackState::kDisposed);

  // 4. Return ? completion.
  if (maybe_error.ToHandle(&existing_error) &&
      !(maybe_error.equals(maybe_original_error))) {
    isolate->Throw(*existing_error);
    return MaybeHandle<Object>();
  }
  return promise;  // it should be a promise or undefined value or hole for sync
                   // deisposal
}

Maybe<bool> JSSyncDisposableStack::DisposeResources(
    Isolate* isolate, DirectHandle<JSSyncDisposableStack> disposable_stack,
    MaybeHandle<Object> maybe_original_error) {
  DCHECK(!IsUndefined(disposable_stack->stack()));
  DCHECK_NE(disposable_stack->state(), DisposableStackState::kDisposed);

  disposable_stack->set_state(DisposableStackState::kDisposed);

  Handle<FixedArray> stack(disposable_stack->stack(), isolate);

  int length = disposable_stack->length();

  MaybeHandle<Object> result;
  MaybeHandle<Object> maybe_error = maybe_original_error;
  Handle<Object> existing_error;

  // 1. For each element resource of
  // disposeCapability.[[DisposableResourceStack]], in reverse list order, do
  while (length > 0) {
    Tagged<Object> stack_type = stack->get(--length);

    Tagged<Object> tagged_method = stack->get(--length);
    Handle<Object> method(tagged_method, isolate);

    Tagged<Object> tagged_value = stack->get(--length);
    Handle<Object> value(tagged_value, isolate);

    Handle<Object> argv[] = {value};

    //  a. Let result be Completion(Dispose(resource.[[ResourceValue]],
    //  resource.[[Hint]], resource.[[DisposeMethod]])).
    auto stack_type_case = static_cast<int>(Cast<Smi>(stack_type).value());
    DisposeMethodCallType call_type = CallTypeBit::decode(stack_type_case);
    DisposeMethodHint hint = HintBit::decode(stack_type_case);

    if (call_type == DisposeMethodCallType::kValueIsReceiver &&
        hint == DisposeMethodHint::kSyncDispose) {
      result = Execution::Call(isolate, method, value, 0, nullptr);
    } else if (call_type == DisposeMethodCallType::kValueIsArgument &&
               hint == DisposeMethodHint::kSyncDispose) {
      result = Execution::Call(isolate, method,
                               ReadOnlyRoots(isolate).undefined_value_handle(),
                               1, argv);
    } else if (call_type == DisposeMethodCallType::kValueIsReceiver &&
               hint == DisposeMethodHint::kAsyncDispose) {
      result = Execution::Call(isolate, method, value, 0, nullptr);

    } else if (call_type == DisposeMethodCallType::kValueIsArgument &&
               hint == DisposeMethodHint::kAsyncDispose) {
      result = Execution::Call(isolate, method,
                               ReadOnlyRoots(isolate).undefined_value_handle(),
                               1, argv);
    }

    //  b. If result is a throw completion, then
    if (result.is_null()) {
      DCHECK(isolate->has_exception());
      Handle<Object> current_error(isolate->exception(), isolate);
      isolate->clear_internal_exception();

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
    }
  }

  // 2. NOTE: After disposeCapability has been disposed, it will never be used
  // again. The contents of disposeCapability.[[DisposableResourceStack]] can be
  // discarded in implementations, such as by garbage collection, at this point.
  // 3. Set disposeCapability.[[DisposableResourceStack]] to a new empty List.
  disposable_stack->set_stack(ReadOnlyRoots(isolate).empty_fixed_array());
  disposable_stack->set_length(0);

  // 4. Return ? completion.
  if (maybe_error.ToHandle(&existing_error) &&
      !(maybe_error.equals(maybe_original_error))) {
    isolate->Throw(*existing_error);
    return Nothing<bool>();
  }
  return Just(true);
}

}  // namespace internal
}  // namespace v8
