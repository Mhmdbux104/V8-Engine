// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/decompression-elimination.h"
#include "src/compiler/node-properties.h"

namespace v8 {
namespace internal {
namespace compiler {

DecompressionElimination::DecompressionElimination(
    Editor* editor, Graph* graph, MachineOperatorBuilder* machine,
    CommonOperatorBuilder* common)
    : AdvancedReducer(editor),
      graph_(graph),
      machine_(machine),
      common_(common) {}

bool DecompressionElimination::IsReduceableConstantOpcode(
    IrOpcode::Value opcode) {
  switch (opcode) {
    case IrOpcode::kInt64Constant:
    case IrOpcode::kHeapConstant:
      return true;
    default:
      return false;
  }
}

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

Node* DecompressionElimination::Get32BitConstant(Node* constant) {
  const Operator* newConstant = nullptr;
  switch (constant->opcode()) {
    case IrOpcode::kInt64Constant:
      newConstant = common()->Int32Constant(
          static_cast<int32_t>(OpParameter<int64_t>(constant->op())));
      break;
    case IrOpcode::kHeapConstant:
      // TODO(v8:8977): The HeapConstant remains as 64 bits. This does not
      // affect the comparison and it will still work correctly. However, we are
      // introducing a 64 bit value in the stream where a 32 bit one will
      // suffice. Currently there is no "CompressedHeapConstant", and
      // introducing a new opcode and handling it correctly throught the
      // pipeline seems that it will involve quite a bit of work.
      return constant;
    default:
      UNREACHABLE();
  }
  DCHECK_NE(newConstant, nullptr);
  return graph()->NewNode(newConstant);
}

Node* DecompressionElimination::GetCompressedNode(Node* decompression) {
  DCHECK_EQ(decompression->InputCount(), 1);
  return decompression->InputAt(0);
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

Reduction DecompressionElimination::ReduceWord64Equal(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kWord64Equal);

  DCHECK_EQ(node->InputCount(), 2);
  Node* lhs = node->InputAt(0);
  Node* rhs = node->InputAt(1);

  if (IrOpcode::IsDecompressOpcode(lhs->opcode()) &&
      IrOpcode::IsDecompressOpcode(rhs->opcode())) {
    // Do a Word32Equal on the two input nodes before they are decompressed
    lhs = GetCompressedNode(lhs);
    rhs = GetCompressedNode(rhs);
    return Replace(graph()->NewNode(machine()->Word32Equal(), lhs, rhs));
  } else if ((IrOpcode::IsDecompressOpcode(lhs->opcode()) &&
              IsReduceableConstantOpcode(rhs->opcode())) ||
             (IrOpcode::IsDecompressOpcode(rhs->opcode()) &&
              IsReduceableConstantOpcode(lhs->opcode()))) {
    // Check which one is the decompress and which one is the constant
    bool lhsIsDecompress =
        IrOpcode::IsDecompressOpcode(node->InputAt(0)->opcode());
    lhs = lhsIsDecompress ? GetCompressedNode(lhs) : Get32BitConstant(lhs);
    rhs = lhsIsDecompress ? Get32BitConstant(rhs) : GetCompressedNode(rhs);
    return Replace(graph()->NewNode(machine()->Word32Equal(), lhs, rhs));
  } else {
    return NoChange();
  }
}

Reduction DecompressionElimination::Reduce(Node* node) {
  DisallowHeapAccess no_heap_access;

  switch (node->opcode()) {
    case IrOpcode::kChangeTaggedToCompressed:
    case IrOpcode::kChangeTaggedSignedToCompressedSigned:
    case IrOpcode::kChangeTaggedPointerToCompressedPointer:
      return ReduceCompress(node);
    case IrOpcode::kWord64Equal:
      return ReduceWord64Equal(node);
    default:
      break;
  }
  return NoChange();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
