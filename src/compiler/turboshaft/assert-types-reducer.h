// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_

#include "src/base/vector.h"
#include "src/codegen/callable.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/frame.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/types.h"
#include "src/heap/parked-scope.h"

namespace v8::internal::compiler::turboshaft {

class DetectReentranceScope {
 public:
  explicit DetectReentranceScope(bool* flag)
      : is_reentrant_(*flag), flag_(flag) {
    *flag_ = true;
  }
  ~DetectReentranceScope() { *flag_ = is_reentrant_; }
  bool IsReentrant() const { return is_reentrant_; }

 private:
  bool is_reentrant_;
  bool* flag_;
};

template <class Next>
class AssertTypesReducer : public Next {
 public:
  using Next::Asm;
  AssertTypesReducer()
      : output_graph_(Asm().output_graph()),
        types_(Asm().output_graph().operation_types()) {}

  uint32_t NoContextConstant() { return IntToSmi(Context::kNoContext); }

  OpIndex ReduceConstant(ConstantOp::Kind kind, ConstantOp::Storage value) {
    OpIndex index = Next::ReduceConstant(kind, value);
    if (!index.valid()) return index;

    const Type& type = types_[index];
    if (type.IsInvalid()) return index;

    DetectReentranceScope reentrance_scope(&emitting_asserts_);
    if (reentrance_scope.IsReentrant()) return index;

    if (kind == ConstantOp::Kind::kWord32) {
      DCHECK(type.Is(Type::Word32()));
      CheckWord32Type(index.id(), index, type);
    } else if (kind == ConstantOp::Kind::kWord64) {
      DCHECK(type.Is(Type::Word64()));
      CheckWord64Type(index.id(), index, type);
    }
    return index;
  }

  void CheckWord32Type(uint32_t op_id, OpIndex value, const Type& type) {
    DCHECK_EQ(type.kind(), Type::Kind::kWord32);
    Handle<TurboshaftType> expected_type = type.AllocateOnHeap(factory());
    base::SmallVector<OpIndex, 6> actual_value_indices = {value};
    CallBuiltin(Builtin::kCheckTurboshaftWord32Type, op_id,
                std::move(actual_value_indices), expected_type);
  }

  void CheckWord64Type(uint32_t op_id, OpIndex value, const Type& type) {
    DCHECK_EQ(type.kind(), Type::Kind::kWord64);
    OpIndex value_high = Asm().Word64ShiftRightLogical(
        value, Asm().Word64Constant(static_cast<uint64_t>(32)));
    OpIndex value_low = value;  // Use implicit truncation to word32.
    Handle<TurboshaftType> expected_type = type.AllocateOnHeap(factory());
    base::SmallVector<OpIndex, 6> actual_value_indices = {value_high,
                                                          value_low};
    CallBuiltin(Builtin::kCheckTurboshaftWord64Type, op_id,
                std::move(actual_value_indices), expected_type);
  }

  void CallBuiltin(Builtin builtin, uint32_t op_id,
                   base::SmallVector<OpIndex, 6> actual_value_indices,
                   Handle<TurboshaftType> expected_type) {
    Callable const callable = Builtins::CallableFor(Asm().isolate(), builtin);
    const CallDescriptor* call_descriptor = Linkage::GetStubCallDescriptor(
        output_graph_.graph_zone(), callable.descriptor(),
        callable.descriptor().GetStackParameterCount(),
        CallDescriptor::kNoFlags, Operator::kNoThrow | Operator::kNoDeopt);

    OpIndex callee = Asm().HeapConstant(callable.code());
    // Add expected type and operation id.
    actual_value_indices.push_back(Asm().HeapConstant(expected_type));
    actual_value_indices.push_back(
        Asm().Word32Constant(static_cast<uint32_t>(IntToSmi(op_id))));
    actual_value_indices.push_back(Asm().Word32Constant(NoContextConstant()));
    Asm().Call(callee,
               {actual_value_indices.data(), actual_value_indices.size()},
               call_descriptor);
  }

 private:
  Factory* factory() { return Asm().isolate()->factory(); }
  Graph& output_graph_;
  const GrowingSidetable<Type>& types_;
  bool emitting_asserts_ = false;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_
