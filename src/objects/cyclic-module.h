// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CYCLIC_MODULE_H_
#define V8_OBJECTS_CYCLIC_MODULE_H_

#include "src/objects/module.h"
#include "torque-generated/bit-fields-tq.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

// The runtime representation of an ECMAScript Cyclic Module Record.
// https://tc39.es/ecma262/#sec-cyclic-module-records
class CyclicModule : public TorqueGeneratedCyclicModule<CyclicModule, Module> {
 public:
  NEVER_READ_ONLY_SPACE
  DECL_VERIFIER(CyclicModule)
  DECL_PRINTER(CyclicModule)

  // Used by builtins to fulfill or reject the promise associated
  // with async CyclicModules.
  static void AsyncModuleExecutionFulfilled(Isolate* isolate,
                                            Handle<CyclicModule> module);
  static void AsyncModuleExecutionRejected(Isolate* isolate,
                                           Handle<CyclicModule> module,
                                           Handle<Object> exception);

 private:
  friend class Factory;
  friend class Module;
  friend class SourceTextModule;

  // Appends a tuple of module and generator to the async parent modules
  // ArrayList.
  inline static void AddAsyncParentModule(Isolate* isolate,
                                          Handle<CyclicModule> module,
                                          Handle<CyclicModule> parent);

  // Returns a CyclicModule, the ith parent in depth first traversal order of a
  // given async child.
  inline Handle<CyclicModule> GetAsyncParentModule(Isolate* isolate, int index);

  // Returns the number of async parent modules for a given async child.
  inline int AsyncParentModuleCount();

  inline bool HasPendingAsyncDependencies();
  inline void IncrementPendingAsyncDependencies();
  inline void DecrementPendingAsyncDependencies();

  // Implementation of spec CyclicModule::Evaluate concrete method.
  static MaybeHandle<Object> Evaluate(Isolate* isolate,
                                      Handle<CyclicModule> module);

  // Implementation of spec InnerModuleEvaluation
  static MaybeHandle<Object> InnerModuleEvaluation(
      Isolate* isolate, Handle<CyclicModule> module,
      ZoneForwardList<Handle<CyclicModule>>* stack, unsigned* dfs_index);

  // Implementation of spec ExecuteAsyncModule.
  static void ExecuteAsyncModule(Isolate* isolate, Handle<CyclicModule> module);

  // Implementation of spec GetAsyncCycleRoot.
  static V8_WARN_UNUSED_RESULT Handle<CyclicModule> GetAsyncCycleRoot(
      Isolate* isolate, Handle<CyclicModule> module);

  // Whether or not this module is an async module. Set during module creation
  // and does not change afterwards.
  DECL_BOOLEAN_ACCESSORS(async)

  // async_evaluating, top_level_capability, pending_async_dependencies, and
  // async_parent_modules are used exclusively during evaluation of async
  // modules and the modules which depend on them.
  //
  // Whether or not this module is async and evaluating or currently evaluating
  // an async child.
  DECL_BOOLEAN_ACCESSORS(async_evaluating)

  // The top level promise capability of this module. Will only be defined
  // for cycle roots.
  DECL_ACCESSORS(top_level_capability, HeapObject)

  // The parent modules of a given async dependency, use async_parent_modules()
  // to retrieve the ArrayList representation.
  DECL_ACCESSORS(async_parent_modules, ArrayList)

  // Bits for flags.
  DEFINE_TORQUE_GENERATED_CYCLIC_MODULE_FLAGS()

  static void Reset(Isolate* isolate, Handle<CyclicModule> module);

  TQ_OBJECT_CONSTRUCTORS(CyclicModule)
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_CYCLIC_MODULE_H_
