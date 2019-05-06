// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_STATIC_ASSERT_REDUCER_H_
#define V8_COMPILER_STATIC_ASSERT_REDUCER_H_

#include "src/base/compiler-specific.h"
#include "src/compiler/graph-reducer.h"
#include "src/globals.h"

namespace v8 {
namespace internal {

// Forward declarations.
class Factory;
class Isolate;

namespace compiler {

// Forward declarations.
class JSGraph;

class V8_EXPORT_PRIVATE StaticAssertReducer final
    : public NON_EXPORTED_BASE(AdvancedReducer) {
 public:
  StaticAssertReducer(Editor* editor, JSGraph* jsgraph, JSHeapBroker* broker);
  ~StaticAssertReducer() final;

  const char* reducer_name() const override { return "StaticAssertReducer"; }

  Reduction Reduce(Node* node) final;

 private:
  JSGraph* const jsgraph_;
  JSHeapBroker* const broker_;

  DISALLOW_COPY_AND_ASSIGN(StaticAssertReducer);
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_STATIC_ASSERT_REDUCER_H_
