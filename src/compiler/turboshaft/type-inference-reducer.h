// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_

#include "src/base/vector.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/sidetable.h"

namespace v8::internal::compiler::turboshaft {

class Typer {
 public:
  static Type TypeConstant(ConstantOp::Kind kind, ConstantOp::Storage value) {
    switch (kind) {
      case ConstantOp::Kind::kFloat32:
        return Type::Float32(value.float32);
      case ConstantOp::Kind::kFloat64:
        return Type::Float64(value.float64);
      case ConstantOp::Kind::kWord32:
        return Type::Word32(static_cast<uint32_t>(value.integral));
      case ConstantOp::Kind::kWord64:
        return Type::Word64(static_cast<uint64_t>(value.integral));
      default:
        return Type::Invalid();
    }
  }
};

template <class Next>
class TypeInferenceReducer : public Next {
 public:
  using Next::Asm;
  TypeInferenceReducer() : types_(Asm().output_graph().operation_types()) {}

  OpIndex ReduceConstant(ConstantOp::Kind kind, ConstantOp::Storage value) {
    OpIndex index = Next::ReduceConstant(kind, value);
    if (!index.valid()) return index;
    types_[index] = Typer::TypeConstant(kind, value);
    return index;
  }

 private:
  GrowingSidetable<Type>& types_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_TYPE_INFERENCE_REDUCER_H_
