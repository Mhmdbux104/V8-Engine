// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/static-assert-reducer.h"

#include "src/compiler/js-graph.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/operator-properties.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

Decision DecideCondition(JSHeapBroker* broker, Node* const cond) {
  switch (cond->opcode()) {
    case IrOpcode::kInt32Constant: {
      Int32Matcher mcond(cond);
      return mcond.Value() ? Decision::kTrue : Decision::kFalse;
    }
    case IrOpcode::kHeapConstant: {
      HeapObjectMatcher mcond(cond);
      return mcond.Ref(broker).BooleanValue() ? Decision::kTrue
                                              : Decision::kFalse;
    }
    default:
      return Decision::kUnknown;
  }
}

}  // namespace

StaticAssertReducer::StaticAssertReducer(Editor* editor, JSGraph* jsgraph,
                                         JSHeapBroker* broker)
    : AdvancedReducer(editor), jsgraph_(jsgraph), broker_(broker) {}

StaticAssertReducer::~StaticAssertReducer() = default;

Reduction StaticAssertReducer::Reduce(Node* node) {
  if (node->opcode() == IrOpcode::kStaticAssert) {
    Node* cond = NodeProperties::GetValueInput(node, 0);
    Decision decision = DecideCondition(broker_, cond);
    if (decision != Decision::kTrue) {
      cond->Print();
      FATAL("Expected static assert to hold, but got non-true input!\n");
    }
    RelaxEffectsAndControls(node);
    return Changed(jsgraph_->UndefinedConstant());
  }
  return NoChange();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
