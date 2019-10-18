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

class V8_EXPORT_PRIVATE REPLMode : public AllStatic {
 public:
  static MaybeHandle<Object> DeclareLet(Isolate* isolate, Handle<String> name,
                                        Handle<Object> initial_value);

  static MaybeHandle<Object> LoadLet(Isolate* isolate, Handle<String> name);

  static MaybeHandle<Object> StoreLet(Isolate* isolate, Handle<String> name,
                                      Handle<Object> value, bool hole_check);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_RUNTIME_REPL_MODE_H_
