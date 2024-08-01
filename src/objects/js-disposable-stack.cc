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
#include "src/objects/js-objects.h"
#include "src/objects/js-promise.h"
#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"
#include "src/objects/oddball.h"

namespace v8 {
namespace internal {

// We implement async resources disposal by promise chaining in
// `DisposeResourcesAwaitPoint`.
Handle<JSReceiver> JSDisposableStackBase::DisposeResourcesAwaitPoint(
    Isolate* isolate, DirectHandle<JSDisposableStackBase> disposable_stack,
    int length, MaybeHandle<Object> result, MaybeHandle<Object> maybe_error) {
  disposable_stack->set_length(length);
  Handle<JSReceiver> promise = isolate->factory()->NewJSPromise();

  Handle<Object> result_handle;
  Handle<Object> existing_error;

  if (result.ToHandle(&result_handle)) {
    Handle<JSFunction> promise_function = isolate->promise_function();
    Handle<Object> argv[] = {result_handle};
    Handle<Object> resolve_result =
        Execution::CallBuiltin(isolate, isolate->promise_resolve(),
                               promise_function, arraysize(argv), argv)
            .ToHandleChecked();
    promise = Cast<JSReceiver>(resolve_result);
  } else {
    JSPromise::Reject(Cast<JSPromise>(promise), maybe_error.ToHandleChecked());
  }

  Handle<Context> async_disposable_stack_context =
      isolate->factory()->NewBuiltinContext(
          isolate->native_context(),
          static_cast<int>(AsyncDisposableStackContextSlots::kLength));
  async_disposable_stack_context->set(
      static_cast<int>(AsyncDisposableStackContextSlots::kStack),
      *disposable_stack);

  if (maybe_error.ToHandle(&existing_error)) {
    async_disposable_stack_context->set(
        static_cast<int>(AsyncDisposableStackContextSlots::kError),
        *existing_error);
  } else {
    async_disposable_stack_context->set(
        static_cast<int>(AsyncDisposableStackContextSlots::kError),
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
  return Cast<JSReceiver>(then_result);
}

// https://arai-a.github.io/ecma262-compare/?pr=3000&id=sec-disposeresources
MaybeHandle<Object> JSDisposableStackBase::DisposeResources(
    Isolate* isolate, DirectHandle<JSDisposableStackBase> disposable_stack,
    MaybeHandle<Object> maybe_original_error,
    DisposableStackResourcesType resources_type) {
  DCHECK(!IsUndefined(disposable_stack->stack()));

  DirectHandle<FixedArray> stack(disposable_stack->stack(), isolate);

  // 1. Let needsAwait be false.
  // 2. Let hasAwaited be false.
  // `false` is assigned to both in the initialization of the DisposableStack.

  int length = disposable_stack->length();

  MaybeHandle<Object> result;
  MaybeHandle<Object> maybe_error = maybe_original_error;
  Handle<Object> existing_error;

  // 3. For each element resource of
  // disposeCapability.[[DisposableResourceStack]], in reverse list order, do
  while (length > 0) {
    //  a. Let value be resource.[[ResourceValue]].
    //  b. Let hint be resource.[[Hint]].
    //  c. Let method be resource.[[DisposeMethod]].
    Tagged<Object> stack_type = stack->get(--length);

    Tagged<Object> tagged_method = stack->get(--length);
    Handle<Object> method(tagged_method, isolate);

    Tagged<Object> tagged_value = stack->get(--length);
    Handle<Object> value(tagged_value, isolate);

    Handle<Object> argv[] = {value};

    auto stack_type_case = static_cast<int>(Cast<Smi>(stack_type).value());
    DisposeMethodCallType call_type =
        DisposeCallTypeBit::decode(stack_type_case);
    DisposeMethodHint hint = DisposeHintBit::decode(stack_type_case);

    //  d. If hint is sync-dispose and needsAwait is true and hasAwaited is
    //  false, then
    if (hint == DisposeMethodHint::kSyncDispose &&
        disposable_stack->needsAwait() == true &&
        disposable_stack->hasAwaited() == false) {
      //  i. Perform ! Await(undefined).
      //  ii. Set needsAwait to false.
      disposable_stack->set_needsAwait(false);
      return DisposeResourcesAwaitPoint(isolate, disposable_stack, length,
                                        isolate->factory()->undefined_value(),
                                        maybe_error);
    }

    //  e. If method is not undefined, then
    if (!IsUndefined(*method)) {
      //    i. Let result be Completion(Call(method, value)).
      if (call_type == DisposeMethodCallType::kValueIsReceiver) {
        result = Execution::Call(isolate, method, value, 0, nullptr);
      } else if (call_type == DisposeMethodCallType::kValueIsArgument) {
        result = Execution::Call(
            isolate, method, ReadOnlyRoots(isolate).undefined_value_handle(), 1,
            argv);
      }

      if (result.is_null()) {
        // iii. If result is a throw completion, then
        DCHECK(isolate->has_exception());
        Handle<Object> current_error(isolate->exception(), isolate);
        isolate->clear_internal_exception();
        maybe_error =
            HandleErrorInDisposal(isolate, maybe_error, current_error);
      }

      //  ii. If result is a normal completion and hint is async-dispose, then
      if (hint == DisposeMethodHint::kAsyncDispose) {
        //     1. Set result to Completion(Await(result.[[Value]])).
        //     2. Set hasAwaited to true.
        DCHECK_NE(resources_type, DisposableStackResourcesType::kAllSync);
        disposable_stack->set_hasAwaited(true);
        return DisposeResourcesAwaitPoint(isolate, disposable_stack, length,
                                          result, maybe_error);
      }

    } else {
      //  Else,
      //  i. Assert: hint is async-dispose.
      DCHECK(hint == DisposeMethodHint::kAsyncDispose);
      //  ii. Set needsAwait to true.
      //  iii. NOTE: This can only indicate a case where either null or
      //  undefined was the initialized value of an await using declaration.
      disposable_stack->set_needsAwait(true);
    }
  }
  // 4. If needsAwait is true and hasAwaited is false, then
  //   a. Perform ! Await(undefined).

  if (disposable_stack->needsAwait() == true &&
      disposable_stack->hasAwaited() == false) {
    disposable_stack->set_hasAwaited(true);
    return DisposeResourcesAwaitPoint(isolate, disposable_stack, length,
                                      isolate->factory()->undefined_value(),
                                      maybe_error);
  }

  // 5. NOTE: After disposeCapability has been disposed, it will never be used
  // again. The contents of disposeCapability.[[DisposableResourceStack]] can be
  // discarded in implementations, such as by garbage collection, at this point.
  // 6. Set disposeCapability.[[DisposableResourceStack]] to a new empty List.
  disposable_stack->set_stack(ReadOnlyRoots(isolate).empty_fixed_array());
  disposable_stack->set_length(0);
  disposable_stack->set_state(DisposableStackState::kDisposed);

  // 7. Return ? completion.
  if (maybe_error.ToHandle(&existing_error)) {
    isolate->Throw(*existing_error);
    return MaybeHandle<Object>();
  }
  return isolate->factory()->undefined_value();
}

}  // namespace internal
}  // namespace v8
