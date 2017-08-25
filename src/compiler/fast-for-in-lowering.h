// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_FAST_FOR_IN_LOWERING_H_
#define V8_COMPILER_FAST_FOR_IN_LOWERING_H_

#include "src/compiler/graph-reducer.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declarations.
class CommonOperatorBuilder;
class JSGraph;
class SimplifiedOperatorBuilder;

// Lowers fast-for-in simplified operators.
class FastForInLowering final : public AdvancedReducer {
 public:
  FastForInLowering(Editor* editor, JSGraph* jsgraph)
      : AdvancedReducer(editor), jsgraph_(jsgraph) {}
  ~FastForInLowering() final {}

  const char* reducer_name() const final { return "FastForInLowering"; }

  Reduction Reduce(Node* node) final;

 private:
  Reduction ReduceFastForInKey(Node* node);
  Reduction ReduceFastForInValue(Node* node);

  Graph* graph() const;
  JSGraph* jsgraph() const { return jsgraph_; }
  CommonOperatorBuilder* common() const;
  SimplifiedOperatorBuilder* simplified() const;

  JSGraph* const jsgraph_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_FAST_FOR_IN_LOWERING_H_
