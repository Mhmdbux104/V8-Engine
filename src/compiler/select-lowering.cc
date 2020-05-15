// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/select-lowering.h"

#include "src/common/ptr-compr-inl.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/diamond.h"
#include "src/compiler/graph-assembler.h"
#include "src/compiler/graph.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/node.h"

namespace v8 {
namespace internal {
namespace compiler {

SelectLowering::SelectLowering(JSGraphAssembler* graph_assembler, Graph* graph)
    : graph_assembler_(graph_assembler), start_(graph->start()) {}

SelectLowering::~SelectLowering() = default;

Reduction SelectLowering::Reduce(Node* node) {
  switch (node->opcode()) {
    case IrOpcode::kSelect:
      return LowerSelect(node);
    case IrOpcode::kWord32Equal:
      return ReduceWord32Equal(node);
    default:
      return NoChange();
  }
}

#define __ gasm()->

Reduction SelectLowering::LowerSelect(Node* node) {
  SelectParameters const p = SelectParametersOf(node->op());

  Node* condition = node->InputAt(0);
  Node* vtrue = node->InputAt(1);
  Node* vfalse = node->InputAt(2);

  gasm()->InitializeEffectControl(start(), start());

  auto done = __ MakeLabel(p.representation());

  __ GotoIf(condition, &done, vtrue);
  __ Goto(&done, vfalse);
  __ Bind(&done);

  return Changed(done.PhiAt(0));
}

#undef __

Reduction SelectLowering::ReduceWord32Equal(Node* node) {
  // A common pattern is to check equality with a known value such as
  // `undefined`. Since those objects can't move, we can easily replace that
  // comparison with a 32-bit constant.
  if (COMPRESS_POINTERS_BOOL) {
    bool changed = false;
    for (int i = 0; i < 2; ++i) {
      Node* input = node->InputAt(i);
      if (input->opcode() == IrOpcode::kHeapConstant) {
        Handle<HeapObject> constant = HeapConstantOf(input->op());
        RootIndex root_index;
        if (gasm()->isolate()->roots_table().IsRootHandle(constant,
                                                          &root_index) &&
            RootsTable::IsImmortalImmovable(root_index)) {
          changed = true;
          node->ReplaceInput(
              i, gasm()->jsgraph()->Int32Constant(
                     static_cast<int32_t>(CompressTagged(constant->ptr()))));
        }
      }
    }
    return changed ? Changed(node) : NoChange();
  }
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
