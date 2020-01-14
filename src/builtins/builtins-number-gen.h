// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_NUMBER_GEN_H_
#define V8_BUILTINS_BUILTINS_NUMBER_GEN_H_

#include "src/codegen/code-stub-assembler.h"
#include "src/codegen/tnode.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

class Context;
struct Float64T;
class Label;
class Object;
class Smi;

// -----------------------------------------------------------------------------
// ES6 section 20.1 Number Objects

class NumberBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit NumberBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  void BitwiseBinaryOpWithFeedback(Operation bitwise_op, TNode<Object> left,
                                   TNode<Object> right, TNode<Context> context,
                                   TVariable<Object>* result,
                                   TVariable<Smi>* feedback) {
    BitwiseBinaryOpWithOptionalFeedback(bitwise_op, left, right, context,
                                        result, feedback);
  }

  void BitwiseBinaryOp(Operation bitwise_op, TNode<Object> left,
                       TNode<Object> right, TNode<Context> context,
                       TVariable<Object>* result) {
    BitwiseBinaryOpWithOptionalFeedback(bitwise_op, left, right, context,
                                        result, nullptr);
  }

 protected:
  void BitwiseBinaryOpWithOptionalFeedback(Operation bitwise_op,
                                           TNode<Object> left,
                                           TNode<Object> right,
                                           TNode<Context> context,
                                           TVariable<Object>* result,
                                           TVariable<Smi>* feedback);

  template <typename Descriptor>
  void EmitBitwiseOp(Operation op) {
    TNode<Object> left = CAST(Parameter(Descriptor::kLeft));
    TNode<Object> right = CAST(Parameter(Descriptor::kRight));
    TNode<Context> context = CAST(Parameter(Descriptor::kContext));

    TVARIABLE(Object, result);
    BitwiseBinaryOp(op, left, right, context, &result);

    Return(result.value());
  }

  template <typename Descriptor>
  void RelationalComparisonBuiltin(Operation op) {
    TNode<Object> lhs = CAST(Parameter(Descriptor::kLeft));
    TNode<Object> rhs = CAST(Parameter(Descriptor::kRight));
    TNode<Context> context = CAST(Parameter(Descriptor::kContext));

    Return(RelationalComparison(op, lhs, rhs, context));
  }

  template <typename Descriptor>
  void UnaryOp(TVariable<Object>* var_input, Label* do_smi, Label* do_double,
               TVariable<Float64T>* var_input_double, Label* do_bigint);

  template <typename Descriptor>
  void BinaryOp(Label* smis, TVariable<Object>* var_left,
                TVariable<Object>* var_right, Label* doubles,
                TVariable<Float64T>* var_left_double,
                TVariable<Float64T>* var_right_double, Label* bigints);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_NUMBER_GEN_H_
