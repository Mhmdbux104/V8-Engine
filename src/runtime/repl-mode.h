// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_RUNTIME_REPL_MODE_H_
#define V8_RUNTIME_REPL_MODE_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {

template <typename T>
class Handle;
class Isolate;
template <typename T>
class MaybeHandle;
class Object;
class String;

// This class implements the logic for REPL-mode. REPL-mode currently allows
// top-level let variables to be re-declared across multiple
// evaluations/scripts.
class V8_EXPORT_PRIVATE REPLMode : public AllStatic {
 public:
  // These two functions declare a let variable on the global REPL object. If
  // a let has already been declared with the same name, they return without
  // any change. The undefined version declares the variable and makes it
  // immediately usable for loads/stores. The hole version is for implementing
  // the temporal dead zone (TDZ). The return value is the JS completion value
  // for declaring a variable - undefined (unless an exception is thrown).
  static MaybeHandle<Object> DeclareLetStoreUndefined(Isolate* isolate,
                                                      Handle<String> name);
  static MaybeHandle<Object> DeclareLetStoreTheHole(Isolate* isolate,
                                                    Handle<String> name);

  // Load a global with |name|. If |name| is not a REPL-mode let variable, then
  // this function defers to the ScriptContextTable and then the global object
  // to find the name. This is essentially a global variable lookup, but we
  // first check the global REPL let object. The return value is the value of
  // the loaded variable or an exception.
  static MaybeHandle<Object> LoadLet(Isolate* isolate, Handle<String> name);

  // Store a global with |name|. This has the same semantics as LoadLet(), in
  // that it defers to the ScriptContextTable and then the global object.
  // |hole_check| determines if we should first load the value (if it was a
  // REPL-mode let) and throw if it is the hole. This is for implementing the
  // TDZ. If |name| is not a REPL-mode let and is not in the ScriptContextTable,
  // then this function stores to the global object, just like a normal global
  // store. The return value is the JS completion value for storing a variable -
  // the stored value (unless an exception is thrown).
  static MaybeHandle<Object> StoreLet(Isolate* isolate, Handle<String> name,
                                      Handle<Object> value, bool hole_check);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_RUNTIME_REPL_MODE_H_
