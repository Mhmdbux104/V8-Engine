// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_DISPOSABLE_STACK_INL_H_
#define V8_OBJECTS_JS_DISPOSABLE_STACK_INL_H_

#include <cstdio>

#include "src/ast/ast.h"
#include "src/base/logging.h"
#include "src/common/message-template.h"
#include "src/execution/isolate.h"
#include "src/handles/handles.h"
#include "src/handles/maybe-handles.h"
#include "src/heap/factory.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/fixed-array.h"
#include "src/objects/heap-object.h"
#include "src/objects/js-disposable-stack.h"
#include "src/objects/js-objects.h"
#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"
#include "src/objects/oddball.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-disposable-stack-tq-inl.inc"

TQ_OBJECT_CONSTRUCTORS_IMPL(JSDisposableStack)

CAST_ACCESSOR(JSDisposableStack)

BIT_FIELD_ACCESSORS(JSDisposableStack, status, state,
                    JSDisposableStack::StateBit)
BIT_FIELD_ACCESSORS(JSDisposableStack, status, length,
                    JSDisposableStack::LengthBits)

inline void JSDisposableStack::Add(Isolate* isolate,
                                   Handle<JSDisposableStack> disposable_stack,
                                   Handle<Object> value,
                                   Handle<Object> method) {
  DCHECK(!IsUndefined(disposable_stack->stack()));
  int length = disposable_stack->length();
  Handle<FixedArray> array(disposable_stack->stack(), isolate);
  array = FixedArray::SetAndGrow(isolate, array, length++, value);
  array = FixedArray::SetAndGrow(isolate, array, length++, method);

  disposable_stack->set_length(length);
  disposable_stack->set_stack(*array);
}

inline MaybeHandle<JSObject> JSDisposableStack::DisposeResources(
    Isolate* isolate, Handle<JSDisposableStack> disposable_stack,
    Handle<JSObject> suppressed_error) {
  DCHECK(!IsUndefined(disposable_stack->stack()));
  Handle<FixedArray> stack(disposable_stack->stack(), isolate);

  int length = disposable_stack->length();

  MaybeHandle<Object> result;
  bool suppressed = false;
  bool single_exception = false;
  Handle<Object> message = isolate->factory()->SuppressedError_string();

  while (length > 0) {
    Tagged<Object> tagged_method = stack->get(--length);
    Handle<Object> method(tagged_method, isolate);

    Tagged<Object> tagged_value = stack->get(--length);
    Handle<Object> value(tagged_value, isolate);

    result = Execution::Call(isolate, method, value, 0, nullptr);

    if (result.is_null()) {
      DCHECK(isolate->has_exception());
      Handle<Object> exception = Handle<Object>(isolate->exception(), isolate);
      isolate->clear_internal_exception();

      if (*suppressed_error != ReadOnlyRoots(isolate).the_hole_value()) {
        suppressed = isolate->factory()
                         ->NewSuppressedErrorAtDisposal(
                             isolate, isolate->suppressed_error_function(),
                             isolate->suppressed_error_function(), message,
                             exception, suppressed_error)
                         .ToHandle(&suppressed_error);

      } else {
        suppressed_error = handle(JSObject::cast(*exception), isolate);
        single_exception = true;
      }
    }
  }

  disposable_stack->set_length(0);
  disposable_stack->set_state(DisposableStackState::kDisposed);

  if (suppressed) {
    THROW_NEW_ERROR(isolate,
                    NewSuppressedError(MessageTemplate::kSuppressedError),
                    JSObject);
  } else if (single_exception) {
    return suppressed_error;
    // THROW_NEW_ERROR(isolate,
    // NewSuppressedError(MessageTemplate::kSuppressedError), JSObject);
  } else {
    return disposable_stack;  // ReadOnlyRoots(isolate).the_hole_value();
  }
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_DISPOSABLE_STACK_INL_H_
