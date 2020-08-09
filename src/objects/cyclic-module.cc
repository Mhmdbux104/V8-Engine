// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/cyclic-module.h"

#include "src/api/api-inl.h"
#include "src/ast/modules.h"
#include "src/heap/heap-inl.h"
#include "src/objects/module-inl.h"
#include "src/objects/objects-inl.h"
#include "src/utils/ostreams.h"

namespace v8 {
namespace internal {

MaybeHandle<Object> CyclicModule::Evaluate(Isolate* isolate,
                                           Handle<CyclicModule> module) {
  // 1. Assert: This call to Evaluate is not happening at the same time as
  // another call to Evaluate within the surrounding agent.
  // 2. Let module be this Cyclic Module Record.
  // 3. Assert: module.[[Status]] is linked or evaluated.
  DCHECK(module->status() == kLinked || module->status() == kEvaluated);
  // 4. If module.[[Status]] is evaluated, set module to
  //    GetAsyncCycleRoot(module).
  if (module->status() == kEvaluated) {
    module = GetAsyncCycleRoot(isolate, module);
  }
  // 5. If module.[[TopLevelCapability]] is not undefined, then
  if (module->top_level_capability().IsJSPromise()) {
    // a. Return module.[[TopLevelCapability]].[[Promise]].
    return handle(JSPromise::cast(module->top_level_capability()), isolate);
  }
  DCHECK(module->top_level_capability().IsUndefined());
  // 6. Let stack be a new empty List.
  Zone zone(isolate->allocator(), ZONE_NAME);
  ZoneForwardList<Handle<CyclicModule>> stack(&zone);
  // 7. Let capability be ! NewPromiseCapability(%Promise%).
  Handle<JSPromise> capability = isolate->factory()->NewJSPromise();
  // 8. Set module.[[TopLevelCapability]] to capability.
  module->set_top_level_capability(*capability);
  DCHECK(module->top_level_capability().IsJSPromise());
  // 9. Let result be InnerModuleEvaluation(module, stack, 0).
  // 10. If result is an abrupt completion, then
  Handle<Object> unused_result;
  unsigned dfs_index = 0;
  if (!InnerModuleEvaluation(isolate, module, &stack, &dfs_index)
           .ToHandle(&unused_result)) {
    // a. For each Cyclic Module Record m in stack, do
    for (auto& descendant : stack) {
      // i. Assert: m.[[Status]] is "evaluating".
      CHECK_EQ(descendant->status(), kEvaluating);
      // ii. Set m.[[Status]] to "evaluated".
      // iii. Set m.[[EvaluationError]] to result.
      descendant->RecordErrorUsingPendingException(isolate);
    }
    // b. Assert: module.[[Status]] is evaluated and module.[[EvaluationError]]
    //    is result.
    CHECK_EQ(module->status(), kEvaluated);
    // c. Perform ! Call(capability.[[Reject]], undefined, « result.[[Value]]
    //    »).
    if (!isolate->is_catchable_by_javascript(isolate->pending_exception())) {
      DCHECK_EQ(module->status(), kErrored);
      DCHECK_EQ(module->exception(), *isolate->factory()->null_value());
      return {};
    }
    isolate->clear_pending_exception();
    JSPromise::Reject(capability, handle(module->exception(), isolate));
  } else {  // 11. Otherwise,
    // a. Assert: module.[[Status]] is evaluated and module.[[EvaluationError]]
    //    is undefined.
    CHECK_EQ(module->status(), kEvaluated);
    // b. If module.[[AsyncEvaluating]] is false, then
    if (!module->async_evaluating()) {
      // i. Perform ! Call(capability.[[Resolve]], undefined, « undefined »).
      JSPromise::Resolve(capability, isolate->factory()->undefined_value())
          .ToHandleChecked();
    }
    // c. Assert: stack is empty.
    DCHECK(stack.empty());
  }
  // 12. Return capability.[[Promise]].
  return capability;
}

MaybeHandle<Object> CyclicModule::InnerModuleEvaluation(
    Isolate* isolate, Handle<CyclicModule> module,
    ZoneForwardList<Handle<CyclicModule>>* stack, unsigned* dfs_index) {
  STACK_CHECK(isolate, MaybeHandle<Object>());

  // InnerModuleEvaluation(module, stack, index)
  // 2. If module.[[Status]] is "evaluated", then
  //    a. If module.[[EvaluationError]] is undefined, return index.
  //       (We return undefined instead)
  if (module->status() == kEvaluated || module->status() == kEvaluating) {
    return isolate->factory()->undefined_value();
  }
  //    b. Otherwise return module.[[EvaluationError]].
  //       (We throw on isolate and return a MaybeHandle<Object>
  //        instead)
  if (module->status() == kErrored) {
    isolate->Throw(module->exception());
    return MaybeHandle<Object>();
  }

  // 4. Assert: module.[[Status]] is "linked".
  CHECK_EQ(module->status(), kLinked);

  // 5. Set module.[[Status]] to "evaluating".
  module->SetStatus(kEvaluating);

  // 6. Set module.[[DFSIndex]] to index.
  module->set_dfs_index(*dfs_index);

  // 7. Set module.[[DFSAncestorIndex]] to index.
  module->set_dfs_ancestor_index(*dfs_index);

  // 8. Set module.[[PendingAsyncDependencies]] to 0.
  DCHECK(!module->HasPendingAsyncDependencies());

  // 9. Set module.[[AsyncParentModules]] to a new empty List.
  Handle<ArrayList> async_parent_modules = ArrayList::New(isolate, 0);
  module->set_async_parent_modules(*async_parent_modules);

  // 10. Set index to index + 1.
  (*dfs_index)++;

  // 11. Append module to stack.
  stack->push_front(module);

  // Recursion.
  Handle<FixedArray> requested_modules(module->requested_modules(), isolate);

  // 12. For each String required that is an element of
  //     module.[[RequestedModules]], do
  for (int i = 0, length = requested_modules->length(); i < length; ++i) {
    Handle<Module> required_module_any(Module::cast(requested_modules->get(i)),
                                       isolate);
    // d. If requiredModule is a Cyclic Module Record, then
    if (required_module_any->IsCyclicModule()) {
      Handle<CyclicModule> required_module(
          CyclicModule::cast(*required_module_any), isolate);
      RETURN_ON_EXCEPTION(
          isolate,
          InnerModuleEvaluation(isolate, required_module, stack, dfs_index),
          Object);

      //    i. Assert: requiredModule.[[Status]] is either "evaluating" or
      //       "evaluated".
      //       (We also assert the module cannot be errored, because if it was
      //        we would have already returned from InnerModuleEvaluation)
      CHECK_GE(required_module->status(), kEvaluating);
      CHECK_NE(required_module->status(), kErrored);

      //   ii.  Assert: requiredModule.[[Status]] is "evaluating" if and
      //        only if requiredModule is in stack.
      SLOW_DCHECK(
          (required_module->status() == kEvaluating) ==
          std::count_if(stack->begin(), stack->end(), [&](Handle<Module> m) {
            return *m == *required_module;
          }));

      //  iii.  If requiredModule.[[Status]] is "evaluating", then
      if (required_module->status() == kEvaluating) {
        //      1. Set module.[[DFSAncestorIndex]] to
        //         min(
        //           module.[[DFSAncestorIndex]],
        //           requiredModule.[[DFSAncestorIndex]]).
        module->set_dfs_ancestor_index(
            std::min(module->dfs_ancestor_index(),
                     required_module->dfs_ancestor_index()));
      } else {
        //   iv. Otherwise,
        //      1. Set requiredModule to GetAsyncCycleRoot(requiredModule).
        required_module = GetAsyncCycleRoot(isolate, required_module);

        //      2. Assert: requiredModule.[[Status]] is "evaluated".
        CHECK_GE(required_module->status(), kEvaluated);

        //      3. If requiredModule.[[EvaluationError]] is not undefined,
        //         return module.[[EvaluationError]].
        //         (If there was an exception on the original required module
        //          we would have already returned. This check handles the case
        //          where the AsyncCycleRoot has an error. Instead of returning
        //          the exception, we throw on isolate and return a
        //          MaybeHandle<Object>)
        if (required_module->status() == kErrored) {
          isolate->Throw(required_module->exception());
          return MaybeHandle<Object>();
        }
      }
      //     v. If requiredModule.[[AsyncEvaluating]] is true, then
      if (required_module->async_evaluating()) {
        //      1. Set module.[[PendingAsyncDependencies]] to
        //         module.[[PendingAsyncDependencies]] + 1.
        module->IncrementPendingAsyncDependencies();

        //      2. Append module to requiredModule.[[AsyncParentModules]].
        AddAsyncParentModule(isolate, required_module, module);
      }
    } else {
      DCHECK(required_module_any->IsSyntheticModule());
      RETURN_ON_EXCEPTION(
          isolate, Module::Evaluate(isolate, required_module_any), Object);
    }
  }

  // The spec returns the module index for proper numbering of dependencies.
  // However, we pass the module index by pointer instead.
  //
  // Before async modules v8 returned the value result from calling next
  // on the module's implicit iterator. We preserve this behavior for
  // synchronous modules, but return undefined for AsyncModules.
  Handle<Object> result = isolate->factory()->undefined_value();

  // 14. If module.[[PendingAsyncDependencies]] is > 0, set
  //     module.[[AsyncEvaluating]] to true.
  if (module->HasPendingAsyncDependencies()) {
    module->set_async_evaluating(true);
  } else if (module->async()) {
    // 15. Otherwise, if module.[[Async]] is true,
    //     perform ! ExecuteAsyncModule(module).
    ExecuteAsyncModule(isolate, module);
  } else {
    // 16. Otherwise, perform ? module.ExecuteModule().
    if (module->IsSourceTextModule()) {
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, result,
          SourceTextModule::ExecuteModuleSync(
              isolate, Handle<SourceTextModule>::cast(module)),
          Object);
    } else {
      UNREACHABLE();
    }
  }

  // 19. If module.[[DFSAncestorIndex]] equals module.[[DFSIndex]], then
  if (module->dfs_ancestor_index() == module->dfs_index()) {
    Handle<CyclicModule> ancestor;
    do {
      DCHECK(stack->front()->IsCyclicModule());
      ancestor = stack->front();
      stack->pop_front();
      ancestor->SetStatus(kEvaluated);
    } while (*ancestor != *module);
  }

  // 20. Return index.
  return result;
}

Handle<CyclicModule> CyclicModule::GetAsyncCycleRoot(
    Isolate* isolate, Handle<CyclicModule> module) {
  // 1. Assert: module.[[Status]] is "evaluated".
  CHECK_GE(module->status(), kEvaluated);

  // 2. If module.[[AsyncParentModules]] is an empty List, return module.
  if (module->AsyncParentModuleCount() == 0) {
    return module;
  }

  // 3. Repeat, while module.[[DFSIndex]] is greater than
  //    module.[[DFSAncestorIndex]],
  while (module->dfs_index() > module->dfs_ancestor_index()) {
    //  a. Assert: module.[[AsyncParentModules]] is a non-empty List.
    DCHECK_GT(module->AsyncParentModuleCount(), 0);

    //  b. Let nextCycleModule be the first element of
    //     module.[[AsyncParentModules]].
    Handle<CyclicModule> next_cycle_module =
        module->GetAsyncParentModule(isolate, 0);

    //  c. Assert: nextCycleModule.[[DFSAncestorIndex]] is less than or equal
    //     to module.[[DFSAncestorIndex]].
    DCHECK_LE(next_cycle_module->dfs_ancestor_index(),
              module->dfs_ancestor_index());

    //  d. Set module to nextCycleModule
    module = next_cycle_module;
  }

  // 4. Assert: module.[[DFSIndex]] is equal to module.[[DFSAncestorIndex]].
  DCHECK_EQ(module->dfs_index(), module->dfs_ancestor_index());

  // 5. Return module.
  return module;
}

void CyclicModule::AsyncModuleExecutionFulfilled(Isolate* isolate,
                                                 Handle<CyclicModule> module) {
  // 1. Assert: module.[[Status]] is "evaluated".
  CHECK(module->status() == kEvaluated || module->status() == kErrored);

  // 2. If module.[[AsyncEvaluating]] is false,
  if (!module->async_evaluating()) {
    //  a. Assert: module.[[EvaluationError]] is not undefined.
    CHECK_EQ(module->status(), kErrored);

    //  b. Return undefined.
    return;
  }

  // 3. Assert: module.[[EvaluationError]] is undefined.
  CHECK_EQ(module->status(), kEvaluated);

  // 4. Set module.[[AsyncEvaluating]] to false.
  module->set_async_evaluating(false);

  // 5. For each Module m of module.[[AsyncParentModules]], do
  for (int i = 0; i < module->AsyncParentModuleCount(); i++) {
    Handle<CyclicModule> m = module->GetAsyncParentModule(isolate, i);

    //  a. If module.[[DFSIndex]] is not equal to module.[[DFSAncestorIndex]],
    //     then
    if (module->dfs_index() != module->dfs_ancestor_index()) {
      //   i. Assert: m.[[DFSAncestorIndex]] is equal to
      //      module.[[DFSAncestorIndex]].
      DCHECK_LE(m->dfs_ancestor_index(), module->dfs_ancestor_index());
    }
    //  b. Decrement m.[[PendingAsyncDependencies]] by 1.
    m->DecrementPendingAsyncDependencies();

    //  c. If m.[[PendingAsyncDependencies]] is 0 and m.[[EvaluationError]] is
    //     undefined, then
    if (!m->HasPendingAsyncDependencies() && m->status() == kEvaluated) {
      //   i. Assert: m.[[AsyncEvaluating]] is true.
      DCHECK(m->async_evaluating());

      //  ii. Let cycleRoot be ! GetAsyncCycleRoot(m).
      auto cycle_root = GetAsyncCycleRoot(isolate, m);

      // iii. If cycleRoot.[[EvaluationError]] is not undefined,
      //      return undefined.
      if (cycle_root->status() == kErrored) {
        return;
      }

      //  iv. If m.[[Async]] is true, then
      if (m->async()) {
        //    1. Perform ! ExecuteAsyncModule(m).
        ExecuteAsyncModule(isolate, m);
      } else {
        DCHECK(module->IsSourceTextModule());
        // v. Otherwise,
        //    1. Let result be m.ExecuteModule().
        //    2. If result is a normal completion,
        Handle<Object> unused_result;
        if (SourceTextModule::ExecuteModuleSync(
                isolate, Handle<SourceTextModule>::cast(m))
                .ToHandle(&unused_result)) {
          //     a. Perform ! AsyncModuleExecutionFulfilled(m).
          AsyncModuleExecutionFulfilled(isolate, m);
        } else {
          //  3. Otherwise,
          //     a. Perform ! AsyncModuleExecutionRejected(m,
          //                                               result.[[Value]]).
          Handle<Object> exception(isolate->pending_exception(), isolate);
          isolate->clear_pending_exception();
          AsyncModuleExecutionRejected(isolate, m, exception);
        }
      }
    }
  }

  // 6. If module.[[TopLevelCapability]] is not undefined, then
  if (!module->top_level_capability().IsUndefined(isolate)) {
    //  a. Assert: module.[[DFSIndex]] is equal to module.[[DFSAncestorIndex]].
    DCHECK_EQ(module->dfs_index(), module->dfs_ancestor_index());

    //  b. Perform ! Call(module.[[TopLevelCapability]].[[Resolve]],
    //                    undefined, «undefined»).
    Handle<JSPromise> capability(
        JSPromise::cast(module->top_level_capability()), isolate);
    JSPromise::Resolve(capability, isolate->factory()->undefined_value())
        .ToHandleChecked();
  }

  // 7. Return undefined.
}

void CyclicModule::AsyncModuleExecutionRejected(Isolate* isolate,
                                                Handle<CyclicModule> module,
                                                Handle<Object> exception) {
  DCHECK(isolate->is_catchable_by_javascript(*exception));

  // 1. Assert: module.[[Status]] is "evaluated".
  CHECK(module->status() == kEvaluated || module->status() == kErrored);

  // 2. If module.[[AsyncEvaluating]] is false,
  if (!module->async_evaluating()) {
    //  a. Assert: module.[[EvaluationError]] is not undefined.
    CHECK_EQ(module->status(), kErrored);

    //  b. Return undefined.
    return;
  }

  // 4. Set module.[[EvaluationError]] to ThrowCompletion(error).
  module->RecordError(isolate, exception);

  // 5. Set module.[[AsyncEvaluating]] to false.
  module->set_async_evaluating(false);

  // 6. For each Module m of module.[[AsyncParentModules]], do
  for (int i = 0; i < module->AsyncParentModuleCount(); i++) {
    Handle<CyclicModule> m = module->GetAsyncParentModule(isolate, i);

    //  a. If module.[[DFSIndex]] is not equal to module.[[DFSAncestorIndex]],
    //     then
    if (module->dfs_index() != module->dfs_ancestor_index()) {
      //   i. Assert: m.[[DFSAncestorIndex]] is equal to
      //      module.[[DFSAncestorIndex]].
      DCHECK_EQ(m->dfs_ancestor_index(), module->dfs_ancestor_index());
    }
    //  b. Perform ! AsyncModuleExecutionRejected(m, error).
    AsyncModuleExecutionRejected(isolate, m, exception);
  }

  // 7. If module.[[TopLevelCapability]] is not undefined, then
  if (!module->top_level_capability().IsUndefined(isolate)) {
    //  a. Assert: module.[[DFSIndex]] is equal to module.[[DFSAncestorIndex]].
    DCHECK(module->dfs_index() == module->dfs_ancestor_index());

    //  b. Perform ! Call(module.[[TopLevelCapability]].[[Reject]],
    //                    undefined, «error»).
    Handle<JSPromise> capability(
        JSPromise::cast(module->top_level_capability()), isolate);
    JSPromise::Reject(capability, exception);
  }

  // 8. Return undefined.
}

void CyclicModule::ExecuteAsyncModule(Isolate* isolate,
                                      Handle<CyclicModule> module) {
  // 1. Assert: module.[[Status]] is "evaluating" or "evaluated".
  CHECK(module->status() == kEvaluating || module->status() == kEvaluated);

  // 2. Assert: module.[[Async]] is true.
  DCHECK(module->async());

  // 3. Set module.[[AsyncEvaluating]] to true.
  module->set_async_evaluating(true);

  // 4. Let capability be ! NewPromiseCapability(%Promise%).
  Handle<JSPromise> capability = isolate->factory()->NewJSPromise();

  // 5. Let stepsFulfilled be the steps of a CallAsyncModuleFulfilled
  Handle<JSFunction> steps_fulfilled(
      isolate->native_context()->call_async_module_fulfilled(), isolate);

  ScopedVector<Handle<Object>> empty_argv(0);

  // 6. Let onFulfilled be CreateBuiltinFunction(stepsFulfilled,
  //                                             «[[Module]]»).
  // 7. Set onFulfilled.[[Module]] to module.
  Handle<JSBoundFunction> on_fulfilled =
      isolate->factory()
          ->NewJSBoundFunction(steps_fulfilled, module, empty_argv)
          .ToHandleChecked();

  // 8. Let stepsRejected be the steps of a CallAsyncModuleRejected.
  Handle<JSFunction> steps_rejected(
      isolate->native_context()->call_async_module_rejected(), isolate);

  // 9. Let onRejected be CreateBuiltinFunction(stepsRejected, «[[Module]]»).
  // 10. Set onRejected.[[Module]] to module.
  Handle<JSBoundFunction> on_rejected =
      isolate->factory()
          ->NewJSBoundFunction(steps_rejected, module, empty_argv)
          .ToHandleChecked();

  // 11. Perform ! PerformPromiseThen(capability.[[Promise]],
  //                                  onFulfilled, onRejected).
  Handle<Object> argv[] = {on_fulfilled, on_rejected};
  Execution::CallBuiltin(isolate, isolate->promise_then(), capability,
                         arraysize(argv), argv)
      .ToHandleChecked();

  // 12. Perform ! module.ExecuteModule(capability).
  if (module->IsSourceTextModule()) {
    // Note: In V8 we have broken module.ExecuteModule into
    // ExecuteModuleSync for synchronous module execution and
    // ExecuteModuleAsync for asynchronous execution.
    SourceTextModule::ExecuteModuleAsync(
        isolate, Handle<SourceTextModule>::cast(module), capability)
        .ToHandleChecked();
  } else {
    UNREACHABLE();
  }

  // 13. Return.
}

void CyclicModule::Reset(Isolate* isolate, Handle<CyclicModule> module) {
  if (module->IsSourceTextModule()) {
    SourceTextModule::Reset(isolate, Handle<SourceTextModule>::cast(module));
  } else {
    // Nothing to do here.
  }
}

}  // namespace internal
}  // namespace v8
