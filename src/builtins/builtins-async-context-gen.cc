// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/builtins.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/objects/descriptor-array.h"
#include "src/objects/js-async-context.h"

namespace v8 {
namespace internal {

class AsyncContextBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit AsyncContextBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  enum WrappedFunctionContextSlot {
    kTargetSlot = Context::MIN_CONTEXT_SLOTS,
    kSnapshotSlot,
    kContextLength,
  };

 protected:
  TNode<Context> CreateWrappedFunctionContext(
      TNode<NativeContext> native_context, TNode<HeapObject> snapshot,
      TNode<JSFunction> target);
  TNode<JSFunction> AllocateWrappedFunction(TNode<NativeContext> native_context,
                                            TNode<HeapObject> snapshot,
                                            TNode<JSFunction> target);
};

TNode<Context> AsyncContextBuiltinsAssembler::CreateWrappedFunctionContext(
    TNode<NativeContext> native_context, TNode<HeapObject> snapshot,
    TNode<JSFunction> target) {
  const TNode<Context> context = AllocateSyntheticFunctionContext(
      native_context, WrappedFunctionContextSlot::kContextLength);
  StoreContextElementNoWriteBarrier(
      context, WrappedFunctionContextSlot::kTargetSlot, target);
  StoreContextElementNoWriteBarrier(
      context, WrappedFunctionContextSlot::kSnapshotSlot, snapshot);
  return context;
}

TNode<JSFunction> AsyncContextBuiltinsAssembler::AllocateWrappedFunction(
    TNode<NativeContext> native_context, TNode<HeapObject> snapshot,
    TNode<JSFunction> target) {
  const TNode<Context> function_context =
      CreateWrappedFunctionContext(native_context, snapshot, target);
  const TNode<Map> function_map = CAST(LoadContextElement(
      native_context, Context::STRICT_FUNCTION_WITHOUT_PROTOTYPE_MAP_INDEX));
  const TNode<SharedFunctionInfo> info =
      AsyncContextWrappedFunctionSharedSFIConstant();

  return AllocateFunctionWithMapAndContext(function_map, info,
                                           function_context);
}

TF_BUILTIN(AsyncContextConstructor, AsyncContextBuiltinsAssembler) {
  auto new_target = Parameter<JSFunction>(Descriptor::kJSNewTarget);
  CSA_DCHECK(this, IsConstructorMap(LoadMap(new_target)));
  TNode<Map> initial_map =
      CAST(LoadJSFunctionPrototypeOrInitialMap(new_target));
  TNode<JSAsyncContext> async_context =
      CAST(AllocateJSObjectFromMap(initial_map));
  Return(async_context);
}

TF_BUILTIN(AsyncContextWrap, AsyncContextBuiltinsAssembler) {
  auto context = Parameter<Context>(Descriptor::kContext);
  auto target = Parameter<JSFunction>(Descriptor::kTarget);

  Label not_callable(this), done(this);
  GotoIfNot(IsCallable(target), &not_callable);

  TNode<NativeContext> native_context = LoadNativeContext(context);
  TNode<HeapObject> snapshot = CAST(
      LoadContextElement(native_context, Context::ASYNC_CONTEXT_STORE_INDEX));
  TNode<JSFunction> wrapped =
      AllocateWrappedFunction(native_context, snapshot, target);
  Return(wrapped);

  BIND(&not_callable);
  ThrowTypeError(context, MessageTemplate::kNotCallable, target);
}

TF_BUILTIN(AsyncContextWrapped, AsyncContextBuiltinsAssembler) {
  auto context = Parameter<Context>(Descriptor::kContext);
  auto argc = UncheckedParameter<Int32T>(Descriptor::kJSActualArgumentsCount);
  TNode<IntPtrT> argc_ptr = ChangeInt32ToIntPtr(argc);
  CodeStubArguments args(this, argc_ptr);

  TNode<HeapObject> snapshot = CAST(
      LoadContextElement(context, WrappedFunctionContextSlot::kSnapshotSlot));
  TNode<HeapObject> target = CAST(
      LoadContextElement(context, WrappedFunctionContextSlot::kTargetSlot));

  TNode<NativeContext> native_context = LoadNativeContext(context);
  TNode<HeapObject> async_context_store = CAST(
      LoadContextElement(native_context, Context::ASYNC_CONTEXT_STORE_INDEX));
  StoreContextElement(native_context, Context::ASYNC_CONTEXT_STORE_INDEX,
                      snapshot);

  Label call_exception(this, Label::kDeferred);

  TVARIABLE(Object, var_exception);
  TNode<Object> result;
  {
    compiler::ScopedExceptionHandler handler(this, &call_exception,
                                             &var_exception);
    TNode<Int32T> args_count = Int32Constant(0);  // args already on the stack
    TNode<FixedArray> argv =
        CAST(AllocateFixedArray(ElementsKind::PACKED_ELEMENTS, argc_ptr));
    StoreFixedArrayElement(argv, 0, args.GetReceiver());
    BuildFastLoop<IntPtrT>(
        IntPtrConstant(0), args.GetLengthWithoutReceiver(),
        [&](TNode<IntPtrT> index) {
          StoreFixedArrayElement(argv, IntPtrAdd(index, IntPtrConstant(1)),
                                 args.AtIndex(index));
        },
        1, LoopUnrollingMode::kNo, IndexAdvanceMode::kPost);

    Callable callable = CodeFactory::CallVarargs(isolate());
    result = CallStub(callable, context, target, args_count, argc, argv);
  }

  StoreContextElement(native_context, Context::ASYNC_CONTEXT_STORE_INDEX,
                      async_context_store);

  args.PopAndReturn(result);

  BIND(&call_exception);
  {
    StoreContextElement(native_context, Context::ASYNC_CONTEXT_STORE_INDEX,
                        async_context_store);
    TNode<HeapObject> message = GetPendingMessage();
    SetPendingMessage(TheHoleConstant());
    CallRuntime(Runtime::kReThrowWithMessage, context, var_exception.value(),
                message);
    Unreachable();
  }
}

}  // namespace internal
}  // namespace v8
