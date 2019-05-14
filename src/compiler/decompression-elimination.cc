// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/decompression-elimination.h"
#include "src/compiler/node-properties.h"

namespace v8 {
namespace internal {
namespace compiler {

DecompressionElimination::DecompressionElimination(
    Editor* editor, Graph* graph, MachineOperatorBuilder* machine)
    : AdvancedReducer(editor), graph_(graph), machine_(machine) {}

bool DecompressionElimination::IsValidDecompress(
    IrOpcode::Value compressOpcode, IrOpcode::Value decompressOpcode) {
  switch (compressOpcode) {
    case IrOpcode::kChangeTaggedToCompressed:
      return IrOpcode::IsDecompressOpcode(decompressOpcode);
    case IrOpcode::kChangeTaggedSignedToCompressedSigned:
      return decompressOpcode ==
             IrOpcode::kChangeCompressedSignedToTaggedSigned;
    case IrOpcode::kChangeTaggedPointerToCompressedPointer:
      return decompressOpcode ==
                 IrOpcode::kChangeCompressedPointerToTaggedPointer ||
             decompressOpcode == IrOpcode::kChangeCompressedToTagged;
    default:
      UNREACHABLE();
  }
}

Reduction DecompressionElimination::ReduceCompress(Node* node) {
  DCHECK(IrOpcode::IsCompressOpcode(node->opcode()));

  DCHECK_EQ(node->InputCount(), 1);
  Node* input_node = node->InputAt(0);
  if (IrOpcode::IsDecompressOpcode(input_node->opcode())) {
    DCHECK(IsValidDecompress(node->opcode(), input_node->opcode()));
    DCHECK_EQ(input_node->InputCount(), 1);
    return Replace(input_node->InputAt(0));
  } else {
    return NoChange();
  }
}

bool DecompressionElimination::IsReduceableComparisonOpcode(
    IrOpcode::Value opcode) {
  switch (opcode) {
    case IrOpcode::kWord64Equal:
    case IrOpcode::kInt64LessThan:
    case IrOpcode::kInt64LessThanOrEqual:
    case IrOpcode::kUint64LessThan:
    case IrOpcode::kUint64LessThanOrEqual:
    case IrOpcode::kFloat64Equal:
    case IrOpcode::kFloat64LessThan:
    case IrOpcode::kFloat64LessThanOrEqual:
      return true;
    default:
      return false;
  }
}

Node* DecompressionElimination::Get32BitComparison(Node* comparison, Node* lhs,
                                                   Node* rhs) {
  const Operator* newComparison = nullptr;
  switch (comparison->opcode()) {
    case IrOpcode::kWord64Equal:
      newComparison = machine()->Word32Equal();
      break;
    case IrOpcode::kInt64LessThan:
      newComparison = machine()->Int32LessThan();
      break;
    case IrOpcode::kInt64LessThanOrEqual:
      newComparison = machine()->Int32LessThanOrEqual();
      break;
    case IrOpcode::kUint64LessThan:
      newComparison = machine()->Uint32LessThan();
      break;
    case IrOpcode::kUint64LessThanOrEqual:
      newComparison = machine()->Uint32LessThanOrEqual();
      break;
    case IrOpcode::kFloat64Equal:
      newComparison = machine()->Float32Equal();
      break;
    case IrOpcode::kFloat64LessThan:
      newComparison = machine()->Float32LessThan();
      break;
    case IrOpcode::kFloat64LessThanOrEqual:
      newComparison = machine()->Float32LessThanOrEqual();
      break;
    default:
      UNREACHABLE();
  }
  DCHECK_NE(newComparison, nullptr);
  return graph()->NewNode(newComparison, lhs, rhs);
}

Reduction DecompressionElimination::ReduceComparison(Node* node) {
  DCHECK(IsReduceableComparisonOpcode(node->opcode()));

  DCHECK_EQ(node->InputCount(), 2);
  Node* lhs = node->InputAt(0);
  Node* rhs = node->InputAt(1);

  if (IrOpcode::IsDecompressOpcode(lhs->opcode()) &&
      IrOpcode::IsDecompressOpcode(rhs->opcode())) {
    return ReduceComparisonTwoDecompresses(node);
  }

  return NoChange();
}

Reduction DecompressionElimination::ReduceComparisonTwoDecompresses(
    Node* node) {
  DCHECK(IsReduceableComparisonOpcode(node->opcode()));
  DCHECK_EQ(node->InputCount(), 2);
  Node* lhs = node->InputAt(0);
  Node* rhs = node->InputAt(1);
  DCHECK(IrOpcode::IsDecompressOpcode(lhs->opcode()));
  DCHECK(IrOpcode::IsDecompressOpcode(rhs->opcode()));

  // Grab the new nodes and insert the new 32 bit comparison
  DCHECK_EQ(lhs->InputCount(), 1);
  Node* newLhs = lhs->InputAt(0);
  DCHECK_EQ(rhs->InputCount(), 1);
  Node* newRhs = rhs->InputAt(0);
  return Replace(Get32BitComparison(node, newLhs, newRhs));
}

Reduction DecompressionElimination::Reduce(Node* node) {
  DisallowHeapAccess no_heap_access;

  switch (node->opcode()) {
    case IrOpcode::kChangeTaggedToCompressed:
    case IrOpcode::kChangeTaggedSignedToCompressedSigned:
    case IrOpcode::kChangeTaggedPointerToCompressedPointer:
      return ReduceCompress(node);
    case IrOpcode::kWord64Equal:
    case IrOpcode::kInt64LessThan:
    case IrOpcode::kInt64LessThanOrEqual:
    case IrOpcode::kUint64LessThan:
    case IrOpcode::kUint64LessThanOrEqual:
    case IrOpcode::kFloat64Equal:
    case IrOpcode::kFloat64LessThan:
    case IrOpcode::kFloat64LessThanOrEqual:
      return ReduceComparison(node);
    default:
      break;
  }
  return NoChange();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
