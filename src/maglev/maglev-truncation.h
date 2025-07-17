// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_TRUNCATION_H_
#define V8_MAGLEV_MAGLEV_TRUNCATION_H_

#include "src/maglev/maglev-basic-block.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

#define TRACE(...)                                               \
  do {                                                           \
    if (V8_UNLIKELY(v8_flags.trace_maglev_truncation)) {         \
      std::cout << "[truncation]: " << __VA_ARGS__ << std::endl; \
    }                                                            \
  } while (false);
#define PRINT(node) PrintNodeLabel(node) << ": " << node->opcode()

// The MaglevTruncationProcessor is an optimization pass that replaces
// floating-point operations with more efficient integer-based equivalents.
// It inspects the inputs of bitwise operations, which implicitly truncate
// their operands to 32-bit integers. If a floating-point input node (e.g.,
// Float64Add) can be proven to produce an integer-representable value, this
// pass replaces it with its integer counterpart (e.g., Int32Add), thus
// avoiding expensive floating-point arithmetic and conversions.

class PropagateTruncation {
 public:
  explicit PropagateTruncation() = default;

  void PreProcessGraph(Graph* graph) {}
  void PostProcessBasicBlock(BasicBlock* block) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(NodeBase* node) { return ProcessResult::kContinue; }

  ProcessResult Process(ValueNode* node) {
    bool can_truncate = node->CanTruncate();
    if (!can_truncate && node->truncation() == Truncation::kDontTruncate) {
      for (Input& input : *node) {
        input.node()->set_truncation(Truncation::kDontTruncate);
      }
      return ProcessResult::kContinue;
    }
    for (Input& input : *node) {
      can_truncate &= input.node()->CanTruncate();
    }
    if (!can_truncate) {
      node->set_truncation(Truncation::kDontTruncate);
      for (Input& input : *node) {
        input.node()->set_truncation(Truncation::kDontTruncate);
      }
    }
    return ProcessResult::kContinue;
  }

  void PostProcessGraph(Graph* graph) {}
};

class MaglevTruncationProcessor {
 public:
  explicit MaglevTruncationProcessor(Graph* graph) : graph_(graph) {}

  constexpr static int kMaxInteger64Log2 = 64;
  constexpr static int kMaxSafeIntegerLog2 = 53;

  void PreProcessGraph(Graph* graph) {}
  void PostProcessBasicBlock(BasicBlock* block) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(NodeBase* node, const ProcessingState& state) {
    return ProcessResult::kContinue;
  }

  ProcessResult Process(ValueNode* node, const ProcessingState& state) {
    if (node->CanTruncate()) {
      Truncate(node);
    }
    return ProcessResult::kContinue;
  }

#define BITWISE_BINOP_PROCESS(Name)                                 \
  ProcessResult Process(Name* node, const ProcessingState& state) { \
    TruncateInput(node, 0);                                         \
    TruncateInput(node, 1);                                         \
    return ProcessResult::kContinue;                                \
  }
  BITWISE_BINOP_PROCESS(Int32BitwiseAnd)
  BITWISE_BINOP_PROCESS(Int32BitwiseOr)
  BITWISE_BINOP_PROCESS(Int32BitwiseXor)
  BITWISE_BINOP_PROCESS(Int32ShiftLeft)
  BITWISE_BINOP_PROCESS(Int32ShiftRight)
  BITWISE_BINOP_PROCESS(Int32ShiftRightLogical)
#undef BITWISE_BINOP_PROCESS

  ProcessResult Process(Int32BitwiseNot* node, const ProcessingState& state) {
    TruncateInput(node, 0);
    return ProcessResult::kContinue;
  }

  ValueNode* Truncate(ValueNode* node) {
    if (node->properties().is_conversion() ||
        node->opcode() == Opcode::kCheckedTruncateNumberOrOddballToInt32 ||
        node->opcode() == Opcode::kTruncateNumberOrOddballToInt32 ||
        node->opcode() == Opcode::kTruncateFloat64ToInt32 ||
        node->opcode() == Opcode::kTruncateUint32ToInt32) {
      return TruncateConversion(node);
    }
    if (node->value_representation() == ValueRepresentation::kInt32) {
      return node;
    }
    switch (node->opcode()) {
      case Opcode::kIdentity:
        // We must have already truncated this input, since we
        // changed to an identity. Just return the wrapped value.
        return node->input(0).node();
        // Constants
#define CASE(Name)      \
  case Opcode::k##Name: \
    return graph_->GetInt32Constant(node->Cast<Name>()->TruncateToInt32());
        CONSTANT_VALUE_NODE_LIST(CASE)
#undef CASE
      // Arithmetic pure operations
      case Opcode::kFloat64Add:
        return OverwriteWith<Int32Add>(node);
      case Opcode::kFloat64Subtract:
        return OverwriteWith<Int32Subtract>(node);
      case Opcode::kFloat64Multiply:
        return OverwriteWith<Int32Multiply>(node);
      case Opcode::kFloat64Divide:
        return OverwriteWith<Int32Divide>(node);
      default:
        if (node->value_representation() == ValueRepresentation::kInt32) {
          return node;
        }
        UNREACHABLE();
    }
  }

  ValueNode* TruncateConversion(ValueNode* node) {
    TRACE("bypassing conversion node " << PRINT(node));
    ValueNode* input = node->input(0).node();
    ValueNode* truncated_input = Truncate(input);
    node->OverwriteWithIdentityTo(truncated_input);
    // Allow the identity to flow through the truncation.
    node->set_truncation(Truncation::kCanTruncate);
    return truncated_input;
  }

  // ProcessResult Process(TruncateNumberOrOddballToInt32* node,
  //                       const ProcessingState& state) {
  //   TruncateInput(node, 0);
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(TruncateFloat64ToInt32* node,
  //                       const ProcessingState& state);
  //                        {
  //   // TruncateInput(node, 0);
  //   ValueNode* input = node->input(s).node();
  //   ValueNode* truncated_input = Truncate(input);
  //   node->OverwriteWithIdentityTo(truncated_input);
  //   // Allow the identity to flow through the truncation.
  //   node->set_can_truncate_to_int32(true);

  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(TruncateUint32ToInt32* node,
  //                       const ProcessingState& state) {
  //   TruncateInput(node, 0);
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(Float64Add* node, const ProcessingState& state) {
  //   if (node->CanTruncateToInt32()) {
  //     TruncateInput(node, 0);
  //     TruncateInput(node, 1);
  //     OverwriteWith<Int32Add>(node);
  //   }
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(Float64Subtract* node, const ProcessingState& state)
  // {
  //   if (node->CanTruncateToInt32()) {
  //     TruncateInput(node, 0);
  //     TruncateInput(node, 1);
  //     OverwriteWith<Int32Subtract>(node);
  //   }
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(Float64Multiply* node, const ProcessingState& state)
  // {
  //   if (node->CanTruncateToInt32()) {
  //     TruncateInput(node, 0);
  //     TruncateInput(node, 1);
  //     OverwriteWith<Int32Multiply>(node);
  //   }
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(Float64Divide* node, const ProcessingState& state) {
  //   if (node->CanTruncateToInt32()) {
  //     TruncateInput(node, 0);
  //     TruncateInput(node, 1);
  //     OverwriteWith<Int32Divide>(node);
  //   }
  //   return ProcessResult::kContinue;
  // }

  void PostProcessGraph(Graph* graph) {}

 private:
  Graph* graph_;

  // bool CanTruncateToInt32(ValueNode* node);

  void TruncateInput(ValueNode* node, int index);
  void UnsafeTruncateInput(ValueNode* node, int index);

  // ValueNode* Truncate(ValueNode* node);

  template <typename NodeT>
  ValueNode* OverwriteWith(ValueNode* node);

  ValueNode* GetInt32Constant(int32_t constant);
  ValueNode* GetTruncatedInt32Constant(double constant);
  Tagged<Object> GetRootConstant(ValueNode* node);
};

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_TRUNCATION_H_
