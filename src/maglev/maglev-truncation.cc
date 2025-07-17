// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-truncation.h"

#include "src/execution/local-isolate-inl.h"
#include "src/maglev/maglev-ir-inl.h"
#include "src/maglev/maglev-ir.h"
#include "src/numbers/conversions-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/oddball-inl.h"

// #define TRACE(...)                                               \
//   do {                                                           \
//     if (V8_UNLIKELY(v8_flags.trace_maglev_truncation)) {         \
//       std::cout << "[truncation]: " << __VA_ARGS__ << std::endl; \
//     }                                                            \
//   } while (false);
// #define PRINT(node) PrintNodeLabel(node) << ": " << node->opcode()

namespace v8::internal::maglev {

// bool MaglevTruncationProcessor::CanTruncateToInt32(ValueNode* node) {
//   // Don't truncate
// }

void MaglevTruncationProcessor::TruncateInput(ValueNode* node, int index) {
  ValueNode* input = node->input(index).node();
  if (input->CanTruncateToInt32()) {
    node->change_input(index, Truncate(input));
  }
}

void MaglevTruncationProcessor::UnsafeTruncateInput(ValueNode* node,
                                                    int index) {
  ValueNode* input = node->input(index).node();
  node->change_input(index, Truncate(input));
}

ProcessResult MaglevTruncationProcessor::Process(TruncateFloat64ToInt32* node,
                                                 const ProcessingState& state) {
  // if (!node->CanTruncateToInt32()) return ProcessResult::kContinue;
  // // TruncateInput(node, 0);
  // ValueNode* input = node->input().node();
  // ValueNode* truncated_input = Truncate(input);
  // node->OverwriteWithIdentityTo(truncated_input);
  // // Allow the identity to flow through the truncation.
  // node->set_can_truncate_to_int32(true);

  return ProcessResult::kContinue;
}

// ValueNode* MaglevTruncationProcessor::Truncate(ValueNode* node) {
//   if (node->properties().is_conversion() ||
//       node->opcode() == Opcode::kCheckedTruncateNumberOrOddballToInt32 ||
//       node->opcode() == Opcode::kTruncateNumberOrOddballToInt32 ||
//       node->opcode() == Opcode::kTruncateFloat64ToInt32 ||
//       node->opcode() == Opcode::kTruncateUint32ToInt32) {
//     TRACE("bypassing conversion node " << PRINT(node));
//     ValueNode* input = node->input(0).node();
//     ValueNode* truncated_input = Truncate(input);
//     node->OverwriteWithIdentityTo(truncated_input);
//     // Allow the identity to flow through the truncation.
//     // node->set_can_truncate_to_int32(true);
//     return truncated_input;
//   }
//   if (node->value_representation() == ValueRepresentation::kInt32) {
//     return node;
//   }
//   switch (node->opcode()) {
//     case Opcode::kIdentity:
//       // We must have already truncated this input, since we
//       // changed to an identity. Just return the wrapped value.
//       return node->input(0).node();
//       // Constants
// #define CASE(Name)      \
//   case Opcode::k##Name: \
//     return graph_->GetInt32Constant(node->Cast<Name>()->TruncateToInt32());
//       CONSTANT_VALUE_NODE_LIST(CASE)
// #undef CASE
//     // Arithmetic pure operations
//     case Opcode::kFloat64Add:
//       return OverwriteWith<Int32Add>(node);
//     case Opcode::kFloat64Subtract:
//       return OverwriteWith<Int32Subtract>(node);
//     case Opcode::kFloat64Multiply:
//       return OverwriteWith<Int32Multiply>(node);
//     case Opcode::kFloat64Divide:
//       return OverwriteWith<Int32Divide>(node);
//     default:
//       if (node->value_representation() == ValueRepresentation::kInt32) {
//         return node;
//       }
//       UNREACHABLE();
//   }
// }

template <typename NodeT>
ValueNode* MaglevTruncationProcessor::OverwriteWith(ValueNode* node) {
  TRACE("overwriting " << PRINT(node));
  UnsafeTruncateInput(node, 0);
  UnsafeTruncateInput(node, 1);
  node->OverwriteWith<NodeT>();
  // TODO(victorgomes): I don't think we should initialize register data in
  // the value node constructor, maybe choose a less prone place for it,
  // before register allocation.
  node->InitializeRegisterData();
  TRACE("   with " << PRINT(node));
  return node;
}

ValueNode* MaglevTruncationProcessor::GetInt32Constant(int32_t constant) {
  return graph_->GetInt32Constant(constant);
}

ValueNode* MaglevTruncationProcessor::GetTruncatedInt32Constant(
    double constant) {
  return GetInt32Constant(DoubleToInt32(constant));
}

Tagged<Object> MaglevTruncationProcessor::GetRootConstant(ValueNode* node) {
  return graph_->broker()->local_isolate()->root(
      node->Cast<RootConstant>()->index());
}

}  // namespace v8::internal::maglev
