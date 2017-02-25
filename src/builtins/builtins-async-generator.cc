// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-async.h"
#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"
#include "src/code-factory.h"
#include "src/code-stub-assembler.h"
#include "src/frames-inl.h"

namespace v8 {
namespace internal {

namespace {

// Describe fields of Context associated with AsyncGeneratorAwait resume
// closures.
class AwaitContext {
 public:
  enum Fields { kGeneratorSlot = Context::MIN_CONTEXT_SLOTS, kLength };
};

class AsyncGeneratorBuiltinsAssembler : public AsyncBuiltinsAssembler {
 public:
  explicit AsyncGeneratorBuiltinsAssembler(CodeAssemblerState* state)
      : AsyncBuiltinsAssembler(state) {}

  void AsyncGeneratorResumeNext(Node* context, Node* generator,
                                Node* continuation, Variable* var_request,
                                Label* if_return = nullptr,
                                Label* if_exception = nullptr,
                                Variable* var_abrupt = nullptr);
  void AsyncGeneratorResumeNext(Node* context, Node* generator,
                                Node* continuation, Label* if_return = nullptr,
                                Label* if_exception = nullptr,
                                Variable* var_abrupt = nullptr);
  void AsyncGeneratorResumeNext(Node* context, Node* generator) {
    Node* continuation =
        LoadObjectField(generator, JSAsyncGeneratorObject::kContinuationOffset);
    AsyncGeneratorResumeNext(context, generator, continuation);
  }

  void AsyncGeneratorResumeNextStep(Node* context, Node* generator, Node* req,
                                    Node* continuation, Label* if_return,
                                    Label* if_eception, Variable* var_abrupt);
  void AsyncGeneratorResumeNextStep(Node* context, Node* generator, Node* req,
                                    Node* continuation);

  void AsyncGeneratorEnqueue(Node* context, Node* generator, Node* value,
                             JSAsyncGeneratorObject::ResumeMode resume_mode,
                             const char* method_name);

  Node* TakeFirstAsyncGeneratorRequestFromQueue(Node* generator);
  Node* TakeFirstAsyncGeneratorRequestFromQueueIfPresent(Node* generator,
                                                         Label* if_not_present);
  void AddAsyncGeneratorRequestToQueue(Node* generator, Node* request);

  Node* AllocateAsyncGeneratorRequest(
      JSAsyncGeneratorObject::ResumeMode resume_mode, Node* resume_value,
      Node* promise);

  // Shared implementation of the catchable and uncatchable variations of Await
  // for AsyncGenerators.
  void AsyncGeneratorAwait(bool is_catchable);
  void AsyncGeneratorAwaitResumeClosure(
      Node* context, Node* value,
      JSAsyncGeneratorObject::ResumeMode resume_mode);
};

// Shared implementation for the 3 Async Iterator protocol methods of Async
// Generators.
void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorEnqueue(
    Node* context, Node* generator, Node* value,
    JSAsyncGeneratorObject::ResumeMode resume_mode, const char* method_name) {
  // AsyncGeneratorEnqueue produces a new Promise, and appends it to the list
  // of async generator requests to be executed. If the generator is not
  // presently executing, then this method will loop through, processing each
  // request from front to back.
  // This loop resides in AsyncGeneratorResumeNext.
  Node* promise = AllocateAndInitJSPromise(context);

  Label enqueue(this), if_receiverisincompatible(this, Label::kDeferred);

  GotoIf(TaggedIsSmi(generator), &if_receiverisincompatible);
  Branch(HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE), &enqueue,
         &if_receiverisincompatible);

  Bind(&enqueue);
  {
    Label done(this);
    Node* const req =
        AllocateAsyncGeneratorRequest(resume_mode, value, promise);

    AddAsyncGeneratorRequestToQueue(generator, req);

    // Let state be generator.[[AsyncGeneratorState]]
    // If state is not "executing", then
    //     Perform AsyncGeneratorResumeNext(Generator)
    // Check if the {receiver} is running or already closed.
    Node* continuation =
        LoadObjectField(generator, JSAsyncGeneratorObject::kContinuationOffset);

    GotoIf(SmiEqual(continuation,
                    SmiConstant(JSAsyncGeneratorObject::kGeneratorExecuting)),
           &done);

    AsyncGeneratorResumeNext(context, generator, continuation);

    Goto(&done);
    Bind(&done);
    Return(promise);
  }

  Bind(&if_receiverisincompatible);
  {
    Node* const error =
        MakeTypeError(MessageTemplate::kIncompatibleMethodReceiver, context,
                      CStringConstant(method_name), generator);

    InternalPromiseReject(context, promise, error, true);
    Return(promise);
  }
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorResumeNext(
    Node* context, Node* generator, Node* continuation, Variable* var_request,
    Label* if_return, Label* if_exception, Variable* var_abrupt) {
  // Loop through each queued request, from first to last, and resuming the
  // generator. Will not resume generator if resumed with an abrupt completion
  // such as via the .throw() or .return() methods, or if an Await is
  // in progress.
  DCHECK_NOT_NULL(var_request);
  Variable var_continuation(this, MachineRepresentation::kTaggedSigned);
  var_continuation.Bind(continuation);

  Variable* loop_vars[] = {var_request, &var_continuation};
  Label loop(this, arraysize(loop_vars),
             reinterpret_cast<Variable**>(loop_vars)),
      done(this);

  Branch(IsUndefined(var_request->value()), &done, &loop);

  Bind(&loop);
  {
    // Stop consuming the AsyncGeneratorRequest queue and resuming the generator
    // if an Await is in progress.
    Node* awaited = LoadObjectField(
        generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset);
    GotoIfNot(IsUndefined(awaited), &done);

    if (if_return != nullptr) {
      DCHECK_NOT_NULL(if_exception);
      DCHECK_NOT_NULL(var_abrupt);
      AsyncGeneratorResumeNextStep(context, generator, var_request->value(),
                                   var_continuation.value(), if_return,
                                   if_exception, var_abrupt);
    } else {
      DCHECK_NULL(if_exception);
      DCHECK_NULL(var_abrupt);
      AsyncGeneratorResumeNextStep(context, generator, var_request->value(),
                                   var_continuation.value());
    }

    var_continuation.Bind(LoadObjectField(
        generator, JSAsyncGeneratorObject::kContinuationOffset));
    var_request->Bind(
        LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset));

    // Continue loop if there is another request queued up.
    Branch(IsUndefined(var_request->value()), &done, &loop);
  }

  Bind(&done);
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorResumeNext(
    Node* context, Node* generator, Node* continuation, Label* if_return,
    Label* if_exception, Variable* var_abrupt) {
  Variable var_request(this, MachineRepresentation::kTagged);
  var_request.Bind(
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset));
  AsyncGeneratorResumeNext(context, generator, continuation, &var_request,
                           if_return, if_exception, var_abrupt);
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorResumeNextStep(
    Node* context, Node* generator, Node* request, Node* continuation,
    Label* if_return, Label* if_exception, Variable* var_abrupt) {
  DCHECK_NOT_NULL(if_return);
  DCHECK(!if_return->is_bound());
  DCHECK_NOT_NULL(if_exception);
  DCHECK(!if_exception->is_bound());
  DCHECK_NOT_NULL(var_abrupt);

  var_abrupt->Bind(UndefinedConstant());
  CSA_SLOW_ASSERT(this, HasInstanceType(request, ASYNC_GENERATOR_REQUEST_TYPE));

  Label loop_next(this);

  // Let completion be next.[[Completion]]
  Node* resume_mode =
      LoadObjectField(request, AsyncGeneratorRequest::kResumeModeOffset);
  Node* value = LoadObjectField(request, AsyncGeneratorRequest::kValueOffset);

  // If completion is an abrupt completion, then
  Label if_abruptcompletion(this), check_ifcompleted(this),
      resume_generator(this);
  Branch(SmiEqual(resume_mode, SmiConstant(JSAsyncGeneratorObject::kNext)),
         &check_ifcompleted, &if_abruptcompletion);

  Bind(&if_abruptcompletion);
  {
    Label check_abruptcompleted(this), if_abruptcompleted(this);

    // If state is "suspendedStart", then
    //     Set generator.[[AsyncGeneratorState]] to "completed"
    //     Set state to "completed"
    GotoIfNot(SmiEqual(continuation, SmiConstant(0)), &check_abruptcompleted);
    StoreObjectFieldNoWriteBarrier(
        generator, JSAsyncGeneratorObject::kContinuationOffset,
        SmiConstant(JSAsyncGeneratorObject::kGeneratorClosed));
    Goto(&if_abruptcompleted);

    Bind(&check_abruptcompleted);
    Branch(SmiEqual(continuation,
                    SmiConstant(JSAsyncGeneratorObject::kGeneratorClosed)),
           &if_abruptcompleted, &resume_generator);

    Bind(&if_abruptcompleted);
    {
      // If state is "completed", then
      //   If completion.[[Type]] is return, then return
      //       ! AsyncGeneratorResolve(generator, completion.[[Value]], true).
      //   Else, return ! AsyncGeneratorReject(generator,
      //   completion.[[Value]])
      var_abrupt->Bind(value);
      Branch(
          SmiEqual(resume_mode, SmiConstant(JSAsyncGeneratorObject::kReturn)),
          if_return, if_exception);
    }
  }

  Bind(&check_ifcompleted);
  {
    // Else if state is "completed", then return !
    // AsyncGeneratorResolve(generator, undefined, true).
    Branch(SmiEqual(continuation,
                    SmiConstant(JSAsyncGeneratorObject::kGeneratorClosed)),
           if_return, &resume_generator);
  }

  Bind(&resume_generator);
  {
    CSA_ASSERT(this, SmiGreaterThanOrEqual(continuation, SmiConstant(0)));
    Node* result = CallStub(CodeFactory::ResumeAsyncGenerator(isolate()),
                            context, value, generator, resume_mode);
    GotoIfException(result, if_exception, var_abrupt);

    // If generator is completed, resolve promise with return value
    Node* new_continuation =
        LoadObjectField(generator, JSAsyncGeneratorObject::kContinuationOffset);
    GotoIfNot(SmiEqual(new_continuation,
                       SmiConstant(JSAsyncGeneratorObject::kGeneratorClosed)),
              &loop_next);
    var_abrupt->Bind(result);
    Goto(if_return);
  }

  Bind(if_return);
  {
    Node* const iter_result =
        CallStub(CodeFactory::CreateIterResultObject(isolate()), context,
                 var_abrupt->value(), TrueConstant());

    Node* const request = TakeFirstAsyncGeneratorRequestFromQueue(generator);
    Node* const promise =
        LoadObjectField(request, AsyncGeneratorRequest::kPromiseOffset);

    PromiseFulfill(context, promise, iter_result, v8::Promise::kFulfilled);
    Goto(&loop_next);
  }

  Bind(if_exception);
  {
    Node* const request = TakeFirstAsyncGeneratorRequestFromQueue(generator);

    // Let promiseCapability be next.[[Capability]].
    Node* promise =
        LoadObjectField(request, AsyncGeneratorRequest::kPromiseOffset);

    // Perform ! Call(promiseCapability.[[Reject]], undefined, « exception »).
    Node* reason = var_abrupt->value();
    InternalPromiseReject(context, promise, reason, true);
    Goto(&loop_next);
  }

  Bind(&loop_next);
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorResumeNextStep(
    Node* context, Node* generator, Node* request, Node* continuation) {
  Variable var_abrupt(this, MachineRepresentation::kTagged);
  Label if_return(this, &var_abrupt);
  Label if_exception(this, &var_abrupt);
  AsyncGeneratorResumeNextStep(context, generator, request, continuation,
                               &if_return, &if_exception, &var_abrupt);
}

Node* AsyncGeneratorBuiltinsAssembler::AllocateAsyncGeneratorRequest(
    JSAsyncGeneratorObject::ResumeMode resume_mode, Node* resume_value,
    Node* promise) {
  CSA_SLOW_ASSERT(this, HasInstanceType(promise, JS_PROMISE_TYPE));
  Node* request = Allocate(AsyncGeneratorRequest::kSize);
  StoreMapNoWriteBarrier(request, Heap::kAsyncGeneratorRequestMapRootIndex);
  StoreObjectFieldNoWriteBarrier(request, AsyncGeneratorRequest::kNextOffset,
                                 UndefinedConstant());
  StoreObjectFieldNoWriteBarrier(request,
                                 AsyncGeneratorRequest::kResumeModeOffset,
                                 SmiConstant(resume_mode));
  StoreObjectFieldNoWriteBarrier(request, AsyncGeneratorRequest::kValueOffset,
                                 resume_value);
  StoreObjectFieldNoWriteBarrier(request, AsyncGeneratorRequest::kPromiseOffset,
                                 promise);
  StoreObjectFieldRoot(request, AsyncGeneratorRequest::kNextOffset,
                       Heap::kUndefinedValueRootIndex);
  return request;
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorAwaitResumeClosure(
    Node* context, Node* value,
    JSAsyncGeneratorObject::ResumeMode resume_mode) {
  Node* const generator =
      LoadContextElement(context, AwaitContext::kGeneratorSlot);
  CSA_SLOW_ASSERT(this,
                  HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE));

  Node* const promise =
      LoadObjectField(generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset);
  CSA_SLOW_ASSERT(this, HasInstanceType(promise, JS_PROMISE_TYPE));
  CSA_SLOW_ASSERT(this,
                  SmiAbove(LoadObjectField(promise, JSPromise::kStatusOffset),
                           SmiConstant(v8::Promise::kPending)));

  StoreObjectFieldNoWriteBarrier(generator,
                                 JSAsyncGeneratorObject::kAwaitedPromiseOffset,
                                 UndefinedConstant());

  CSA_SLOW_ASSERT(
      this,
      SmiGreaterThanOrEqual(
          LoadObjectField(generator,
                          JSAsyncGeneratorObject::kContinuationOffset),
          SmiConstant(0)));

  // `request` needs to be available here so that jumping to the `if_return`
  // branch (bound within a loop) can continue the loop correctly.
  Variable var_request(this, MachineRepresentation::kTagged);
  var_request.Bind(
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset));

  Variable var_abrupt(this, MachineRepresentation::kTagged);
  Label if_return(this, &var_abrupt), if_exception(this, &var_abrupt),
      resume_next_loop(this);

  Node* result = CallStub(CodeFactory::ResumeAwaitedAsyncGenerator(isolate()),
                          context, value, generator, SmiConstant(resume_mode));
  GotoIfException(result, &if_exception, &var_abrupt);

  Node* continuation =
      LoadObjectField(generator, JSAsyncGeneratorObject::kContinuationOffset);
  GotoIfNot(SmiEqual(continuation,
                     SmiConstant(JSAsyncGeneratorObject::kGeneratorClosed)),
            &resume_next_loop);

  var_abrupt.Bind(result);
  Goto(&if_return);

  Bind(&resume_next_loop);
  // ResumeAwaitedAsyncGenerator() may have resolved or rejected the initial
  // request. Reload to ensure that the loop may be aborted.
  var_request.Bind(
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset));
  AsyncGeneratorResumeNext(context, generator, continuation, &var_request,
                           &if_return, &if_exception, &var_abrupt);
}

void AsyncGeneratorBuiltinsAssembler::AsyncGeneratorAwait(bool is_catchable) {
  Node* generator = Parameter(1);
  Node* value = Parameter(2);
  Node* context = Parameter(5);

  CSA_ASSERT_JS_ARGC_EQ(this, 2);

  CSA_SLOW_ASSERT(this,
                  HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE));

  Node* const request =
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset);
  CSA_ASSERT(this, WordNotEqual(request, UndefinedConstant()));

  NodeGenerator1 closure_context = [&](Node* native_context) -> Node* {
    Node* const context =
        CreatePromiseContext(native_context, AwaitContext::kLength);
    StoreContextElementNoWriteBarrier(context, AwaitContext::kGeneratorSlot,
                                      generator);
    return context;
  };

  Node* outer_promise =
      LoadObjectField(request, AsyncGeneratorRequest::kPromiseOffset);

  const int resolve_index = Context::ASYNC_GENERATOR_AWAIT_RESOLVE_SHARED_FUN;
  const int reject_index = Context::ASYNC_GENERATOR_AWAIT_REJECT_SHARED_FUN;

  Node* promise =
      Await(context, generator, value, outer_promise, closure_context,
            resolve_index, reject_index, is_catchable);

  CSA_SLOW_ASSERT(
      this,
      IsUndefined(LoadObjectField(
          generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset)));
  StoreObjectField(generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset,
                   promise);
  Return(UndefinedConstant());
}

void AsyncGeneratorBuiltinsAssembler::AddAsyncGeneratorRequestToQueue(
    Node* generator, Node* request) {
  Variable var_current(this, MachineRepresentation::kTagged);
  Label empty(this), loop(this, &var_current), done(this);

  var_current.Bind(
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset));
  Branch(IsUndefined(var_current.value()), &empty, &loop);

  Bind(&empty);
  {
    StoreObjectField(generator, JSAsyncGeneratorObject::kQueueOffset, request);
    Goto(&done);
  }

  Bind(&loop);
  {
    Label loop_next(this), next_empty(this);
    Node* current = var_current.value();
    Node* next = LoadObjectField(current, AsyncGeneratorRequest::kNextOffset);

    Branch(IsUndefined(next), &next_empty, &loop_next);
    Bind(&next_empty);
    {
      StoreObjectField(current, AsyncGeneratorRequest::kNextOffset, request);
      Goto(&done);
    }

    Bind(&loop_next);
    {
      var_current.Bind(next);
      Goto(&loop);
    }
  }
  Bind(&done);
}

Node* AsyncGeneratorBuiltinsAssembler::TakeFirstAsyncGeneratorRequestFromQueue(
    Node* generator) {
  // Removes and returns the first AsyncGeneratorRequest from a
  // JSAsyncGeneratorObject's queue. Asserts that the queue is not empty.
  CSA_ASSERT(this, HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE));
  Node* request =
      LoadObjectField(generator, JSAsyncGeneratorObject::kQueueOffset);
  CSA_ASSERT(this, WordNotEqual(request, UndefinedConstant()));

  Node* next = LoadObjectField(request, AsyncGeneratorRequest::kNextOffset);

  StoreObjectField(generator, JSAsyncGeneratorObject::kQueueOffset, next);
  return request;
}
}  // namespace

// https://tc39.github.io/proposal-async-iteration/
// Section #sec-asyncgenerator-prototype-next
TF_BUILTIN(AsyncGeneratorPrototypeNext, AsyncGeneratorBuiltinsAssembler) {
  Node* const generator = Parameter(0);
  Node* const value = Parameter(1);
  Node* const context = Parameter(4);
  AsyncGeneratorEnqueue(context, generator, value,
                        JSAsyncGeneratorObject::kNext,
                        "[AsyncGenerator].prototype.next");
}

// https://tc39.github.io/proposal-async-iteration/
// Section #sec-asyncgenerator-prototype-return
TF_BUILTIN(AsyncGeneratorPrototypeReturn, AsyncGeneratorBuiltinsAssembler) {
  Node* generator = Parameter(0);
  Node* value = Parameter(1);
  Node* context = Parameter(4);
  AsyncGeneratorEnqueue(context, generator, value,
                        JSAsyncGeneratorObject::kReturn,
                        "[AsyncGenerator].prototype.return");
}

// https://tc39.github.io/proposal-async-iteration/
// Section #sec-asyncgenerator-prototype-throw
TF_BUILTIN(AsyncGeneratorPrototypeThrow, AsyncGeneratorBuiltinsAssembler) {
  Node* generator = Parameter(0);
  Node* value = Parameter(1);
  Node* context = Parameter(4);
  AsyncGeneratorEnqueue(context, generator, value,
                        JSAsyncGeneratorObject::kThrow,
                        "[AsyncGenerator].prototype.throw");
}

TF_BUILTIN(AsyncGeneratorYield, AsyncGeneratorBuiltinsAssembler) {
  Node* const generator = Parameter(0);
  Node* const value = Parameter(1);
  Node* const context = Parameter(4);

  CSA_ASSERT_JS_ARGC_EQ(this, 1);
  CSA_SLOW_ASSERT(this,
                  HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE));

  Node* request = TakeFirstAsyncGeneratorRequestFromQueue(generator);
  Node* const promise =
      LoadObjectField(request, AsyncGeneratorRequest::kPromiseOffset);

  // The request Promise must still be pending at this point.
  CSA_ASSERT(this,
             SmiEqual(LoadObjectField(promise, JSPromise::kStatusOffset),
                      SmiConstant(v8::Promise::kPending)));

  // If a yield expression is reached, we must not be awaiting any value.
  CSA_ASSERT(this,
             IsUndefined(LoadObjectField(
                 generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset)));

  Node* const iter_result =
      CallStub(CodeFactory::CreateIterResultObject(isolate()), context, value,
               FalseConstant());

  PromiseFulfill(context, promise, iter_result, v8::Promise::kFulfilled);

  // Per spec, AsyncGeneratorResolve performs AsyncGeneratorResumeNext().
  // Avoid doing that here to mitigate the risk of a stack overflow, as the
  // generator will be resumed again by whatever queued the generator request.

  Return(UndefinedConstant());
}

TF_BUILTIN(AsyncGeneratorRawYield, AsyncGeneratorBuiltinsAssembler) {
  Node* const generator = Parameter(0);
  Node* const value = Parameter(1);
  Node* const context = Parameter(4);

  CSA_ASSERT_JS_ARGC_EQ(this, 1);
  CSA_SLOW_ASSERT(this,
                  HasInstanceType(generator, JS_ASYNC_GENERATOR_OBJECT_TYPE));

  Node* request = TakeFirstAsyncGeneratorRequestFromQueue(generator);

  Node* const promise =
      LoadObjectField(request, AsyncGeneratorRequest::kPromiseOffset);

  // The request Promise must still be pending at this point.
  CSA_SLOW_ASSERT(this,
                  SmiEqual(LoadObjectField(promise, JSPromise::kStatusOffset),
                           SmiConstant(v8::Promise::kPending)));

  // If a yield expression is reached, we must not be awaiting any value.
  CSA_SLOW_ASSERT(
      this,
      IsUndefined(LoadObjectField(
          generator, JSAsyncGeneratorObject::kAwaitedPromiseOffset)));

  InternalResolvePromise(context, promise, value);

  // Per spec, AsyncGeneratorResolve performs AsyncGeneratorResumeNext().
  // Avoid doing that here to mitigate the risk of a stack overflow, as the
  // generator will be resumed again by whatever queued the generator request.

  Return(UndefinedConstant());
}

TF_BUILTIN(AsyncGeneratorAwaitResolveClosure, AsyncGeneratorBuiltinsAssembler) {
  Node* value = Parameter(1);
  Node* context = Parameter(4);

  AsyncGeneratorAwaitResumeClosure(context, value,
                                   JSAsyncGeneratorObject::kNext);
  Return(UndefinedConstant());
}

TF_BUILTIN(AsyncGeneratorAwaitRejectClosure, AsyncGeneratorBuiltinsAssembler) {
  Node* value = Parameter(1);
  Node* context = Parameter(4);

  AsyncGeneratorAwaitResumeClosure(context, value,
                                   JSAsyncGeneratorObject::kThrow);
  Return(UndefinedConstant());
}

TF_BUILTIN(AsyncGeneratorAwaitUncaught, AsyncGeneratorBuiltinsAssembler) {
  const bool kIsCatchable = false;
  AsyncGeneratorAwait(kIsCatchable);
}

TF_BUILTIN(AsyncGeneratorAwaitCaught, AsyncGeneratorBuiltinsAssembler) {
  const bool kIsCatchable = true;
  AsyncGeneratorAwait(kIsCatchable);
}

}  // namespace internal
}  // namespace v8
