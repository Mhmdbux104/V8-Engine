// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/type-assertions-reducer.h"

#include "src/compiler/node-properties.h"

namespace v8 {
namespace internal {
namespace compiler {

TypeAssertionsReducer::TypeAssertionsReducer(Editor* editor, JSGraph* jsgraph)
    : AdvancedReducer(editor), jsgraph_(jsgraph) {}

TypeAssertionsReducer::~TypeAssertionsReducer() = default;


Reduction TypeAssertionsReducer::Reduce(Node* node) {
  if (node->opcode() == IrOpcode::kCheckType || !NodeProperties::IsTyped(node)) {
    return NoChange();
  }
  Type type = NodeProperties::GetType(node);
  if (!type.IsRange()) {
    return NoChange();
  }

  Node* assertion = graph()->NewNode(simplified()->CheckType(type), node);
  NodeProperties::SetType(assertion, type);
  return Replace(assertion);  // don't revisit
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
