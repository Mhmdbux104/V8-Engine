// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/add-type-assertions-reducer.h"

#include "src/compiler/node-properties.h"

namespace v8 {
namespace internal {
namespace compiler {

AddTypeAssertionsReducer::AddTypeAssertionsReducer(Editor* editor,
                                                   JSGraph* jsgraph)
    : AdvancedReducer(editor), jsgraph_(jsgraph) {}

AddTypeAssertionsReducer::~AddTypeAssertionsReducer() = default;

Reduction AddTypeAssertionsReducer::Reduce(Node* node) {
  if (node->opcode() == IrOpcode::kCheckType ||
      node->opcode() == IrOpcode::kPhi || !NodeProperties::IsTyped(node)) {
    return NoChange();
  }
  Type type = NodeProperties::GetType(node);
  if (!type.IsRange()) {
    return NoChange();
  }

  Node* assertion = graph()->NewNode(simplified()->CheckType(type), node);
  NodeProperties::SetType(assertion, type);
  ReplaceWithValue(node, assertion, node, node);
  NodeProperties::ReplaceValueInput(assertion, node, 0);
  return NoChange();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
