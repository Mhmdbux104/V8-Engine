// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_NUMBER_TYPE_NARROWING_REDUCER_H_
#define V8_COMPILER_NUMBER_TYPE_NARROWING_REDUCER_H_

#include "src/base/compiler-specific.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/operation-typer.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class JSGraph;
class VariableLimitOptimizer;

class V8_EXPORT_PRIVATE NumberTypeNarrowingReducer final
    : public NON_EXPORTED_BASE(AdvancedReducer) {
 public:
  NumberTypeNarrowingReducer(Editor* editor, JSGraph* jsgraph,
                             JSHeapBroker* broker,
                             VariableLimitOptimizer* range_variable_optimizer);
  ~NumberTypeNarrowingReducer() final;

  const char* reducer_name() const override {
    return "NumberTypeNarrowingReducer";
  }

  Reduction Reduce(Node* node) final;

 private:
  JSGraph* jsgraph() const { return jsgraph_; }
  Graph* graph() const;
  Zone* zone() const;
  VariableLimitOptimizer* range_variable_optimizer() const {
    return range_variable_optimizer_;
  }

  JSGraph* const jsgraph_;
  OperationTyper op_typer_;
  VariableLimitOptimizer* const range_variable_optimizer_;

  Type TryVariableLimitOptimizer(Node*, Node*);

  DISALLOW_COPY_AND_ASSIGN(NumberTypeNarrowingReducer);
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_NUMBER_TYPE_NARROWING_REDUCER_H_
