// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-async-gen.h"
#include "src/builtins/builtins-utils-gen.h"

namespace v8 {
namespace internal {

using compiler::Node;

namespace {
// Describe fields of Context associated with the AsyncIterator unwrap closure.
class ValueUnwrapContext {
 public:
  enum Fields { kDoneSlot = Context::MIN_CONTEXT_SLOTS, kLength };
};

}  // namespace

Node* AsyncBuiltinsAssembler::Await(
    Node* context, Node* generator, Node* value, Node* outer_promise,
    int context_length, const ContextInitializer& init_closure_context,
    int on_resolve_context_index, int on_reject_context_index,
    bool is_predicted_as_caught) {
  DCHECK_GE(context_length, Context::MIN_CONTEXT_SLOTS);

  Node* const native_context = LoadNativeContext(context);
  Node* const promise_fun =
      LoadContextElement(native_context, Context::PROMISE_FUNCTION_INDEX);
  Node* const promise_map =
      LoadObjectField(promise_fun, JSFunction::kPrototypeOrInitialMapOffset);
  Node* const function_map = LoadContextElement(
      native_context, Context::STRICT_FUNCTION_WITHOUT_PROTOTYPE_MAP_INDEX);

  // Allocate 2 JSPromise, 2 JSFunctions and a function context in new space
  Node* const promise_ptrs = LoadMapInstanceSize(promise_map);
  Node* const function_ptrs = LoadMapInstanceSize(function_map);

  // 2x JSPromise + 2x JSFunction
  Node* const num_ptrs = WordShl(IntPtrAdd(promise_ptrs, function_ptrs), 1);
  int context_size = FixedArray::SizeFor(context_length);
  Node* const total_size = ElementOffsetFromIndex(
      num_ptrs, FAST_ELEMENTS, INTPTR_PARAMETERS, context_size);

  Node* const closure_context = AllocateInNewSpace(total_size);
  {
    // Initialize closure context
    StoreMapNoWriteBarrier(closure_context, Heap::kFunctionContextMapRootIndex);
    StoreObjectFieldNoWriteBarrier(closure_context, FixedArray::kLengthOffset,
                                   SmiConstant(context_length));

    StoreContextElementNoWriteBarrier(
        closure_context, Context::CLOSURE_INDEX,
        LoadContextElement(native_context, Context::CLOSURE_INDEX));
    StoreContextElementNoWriteBarrier(closure_context, Context::PREVIOUS_INDEX,
                                      UndefinedConstant());
    StoreContextElementNoWriteBarrier(closure_context, Context::EXTENSION_INDEX,
                                      TheHoleConstant());
    StoreContextElementNoWriteBarrier(
        closure_context, Context::NATIVE_CONTEXT_INDEX, native_context);
    init_closure_context(closure_context);
  }

  // Let promiseCapability be ! NewPromiseCapability(%Promise%).
  Node* const promise_size = TimesPointerSize(promise_ptrs);
  Node* const wrapped_value = InnerAllocate(closure_context, context_size);
  {
    // Initialize Promise
    StoreMapNoWriteBarrier(wrapped_value, promise_map);
    InitializeJSObjectFromMap(wrapped_value, promise_map, promise_size,
                              EmptyFixedArrayConstant(),
                              EmptyFixedArrayConstant());
    PromiseInit(wrapped_value);
  }

  Node* const throwaway = InnerAllocate(wrapped_value, promise_size);
  {
    // Initialize throwawayPromise
    StoreMapNoWriteBarrier(throwaway, promise_map);
    InitializeJSObjectFromMap(throwaway, promise_map, promise_size,
                              EmptyFixedArrayConstant(),
                              EmptyFixedArrayConstant());
    PromiseInit(throwaway);
  }

  auto InitializeHandlerClosure = [=](Node* fun, Node* shared_info) {
    Node* const code = BitcastTaggedToWord(
        LoadObjectField(shared_info, SharedFunctionInfo::kCodeOffset));
    Node* const code_entry =
        IntPtrAdd(code, IntPtrConstant(Code::kHeaderSize - kHeapObjectTag));

    StoreMapNoWriteBarrier(fun, function_map);
    StoreObjectFieldRoot(fun, JSObject::kPropertiesOffset,
                         Heap::kEmptyFixedArrayRootIndex);
    StoreObjectFieldRoot(fun, JSObject::kElementsOffset,
                         Heap::kEmptyFixedArrayRootIndex);
    StoreObjectFieldRoot(fun, JSFunction::kFeedbackVectorOffset,
                         Heap::kUndefinedCellRootIndex);
    StoreObjectFieldRoot(fun, JSFunction::kPrototypeOrInitialMapOffset,
                         Heap::kTheHoleValueRootIndex);
    StoreObjectFieldNoWriteBarrier(fun, JSFunction::kSharedFunctionInfoOffset,
                                   shared_info);
    StoreObjectFieldNoWriteBarrier(fun, JSFunction::kContextOffset,
                                   closure_context);
    StoreObjectFieldNoWriteBarrier(fun, JSFunction::kCodeEntryOffset,
                                   code_entry,
                                   MachineType::PointerRepresentation());
    StoreObjectFieldRoot(fun, JSFunction::kNextFunctionLinkOffset,
                         Heap::kUndefinedValueRootIndex);
  };

  Node* const on_resolve = InnerAllocate(throwaway, promise_size);
  {
    // Initialize resolve handler
    Node* const on_resolve_shared =
        LoadContextElement(native_context, on_resolve_context_index);
    InitializeHandlerClosure(on_resolve, on_resolve_shared);
  }

  Node* const function_size = TimesPointerSize(function_ptrs);
  Node* const on_reject = InnerAllocate(on_resolve, function_size);
  {
    // Initialize reject handler
    Node* const on_reject_shared =
        LoadContextElement(native_context, on_reject_context_index);
    InitializeHandlerClosure(on_reject, on_reject_shared);
  }

  Label out(this);
  GotoIfNot(IsPromiseHookEnabledOrDebugIsActive(), &out);
  CallRuntime(Runtime::kPromiseHookInit, context, wrapped_value, outer_promise);
  CallRuntime(Runtime::kPromiseHookInit, context, throwaway, wrapped_value);
  Goto(&out);
  BIND(&out);

  // Perform ! Call(promiseCapability.[[Resolve]], undefined, « promise »).
  CallBuiltin(Builtins::kResolveNativePromise, context, wrapped_value, value);

  // The Promise will be thrown away and not handled, but it shouldn't trigger
  // unhandled reject events as its work is done
  PromiseSetHandledHint(throwaway);
  PromiseSetHasHandler(throwaway);

  Label do_perform_promise_then(this);
  GotoIfNot(IsDebugActive(), &do_perform_promise_then);
  {
    Label common(this);
    GotoIf(TaggedIsSmi(value), &common);
    GotoIfNot(HasInstanceType(value, JS_PROMISE_TYPE), &common);
    {
      // Mark the reject handler callback to be a forwarding edge, rather
      // than a meaningful catch handler
      Node* const key =
          HeapConstant(factory()->promise_forwarding_handler_symbol());
      CallRuntime(Runtime::kSetProperty, context, on_reject, key,
                  TrueConstant(), SmiConstant(STRICT));

      if (is_predicted_as_caught) PromiseSetHandledHint(value);
    }

    Goto(&common);
    BIND(&common);
    // Mark the dependency to outer Promise in case the throwaway Promise is
    // found on the Promise stack
    CSA_SLOW_ASSERT(this, HasInstanceType(outer_promise, JS_PROMISE_TYPE));

    Node* const key = HeapConstant(factory()->promise_handled_by_symbol());
    CallRuntime(Runtime::kSetProperty, context, throwaway, key, outer_promise,
                SmiConstant(STRICT));
  }

  Goto(&do_perform_promise_then);
  BIND(&do_perform_promise_then);

  CallBuiltin(Builtins::kPerformNativePromiseThen, context, wrapped_value,
              on_resolve, on_reject, throwaway);

  return wrapped_value;
}

Node* AsyncBuiltinsAssembler::CreateUnwrapClosure(Node* native_context,
                                                  Node* done) {
  Node* const map = LoadContextElement(
      native_context, Context::STRICT_FUNCTION_WITHOUT_PROTOTYPE_MAP_INDEX);
  Node* const on_fulfilled_shared = LoadContextElement(
      native_context, Context::ASYNC_ITERATOR_VALUE_UNWRAP_SHARED_FUN);
  CSA_ASSERT(this,
             HasInstanceType(on_fulfilled_shared, SHARED_FUNCTION_INFO_TYPE));
  Node* const closure_context =
      AllocateAsyncIteratorValueUnwrapContext(native_context, done);
  return AllocateFunctionWithMapAndContext(map, on_fulfilled_shared,
                                           closure_context);
}

Node* AsyncBuiltinsAssembler::AllocateAsyncIteratorValueUnwrapContext(
    Node* native_context, Node* done) {
  CSA_ASSERT(this, IsNativeContext(native_context));
  CSA_ASSERT(this, IsBoolean(done));

  Node* const context =
      CreatePromiseContext(native_context, ValueUnwrapContext::kLength);
  StoreContextElementNoWriteBarrier(context, ValueUnwrapContext::kDoneSlot,
                                    done);
  return context;
}

TF_BUILTIN(AsyncIteratorValueUnwrap, AsyncBuiltinsAssembler) {
  Node* const value = Parameter(Descriptor::kValue);
  Node* const context = Parameter(Descriptor::kContext);

  Node* const done = LoadContextElement(context, ValueUnwrapContext::kDoneSlot);
  CSA_ASSERT(this, IsBoolean(done));

  Node* const unwrapped_value =
      CallBuiltin(Builtins::kCreateIterResultObject, context, value, done);

  Return(unwrapped_value);
}

}  // namespace internal
}  // namespace v8
