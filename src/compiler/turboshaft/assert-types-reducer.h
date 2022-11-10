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
//#include "src/objects/turboshaft-types-inl.h"
#include "v8-internal.h"

namespace v8::internal::compiler::turboshaft {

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
    if (emitting_asserts_) return index;

    const Type& type = types_[index];
    if (type.IsInvalid()) return index;

    if (kind == ConstantOp::Kind::kWord32) {
      DCHECK_EQ(emitting_asserts_, false);
      DCHECK(type.Is(Type::Word32()));
      emitting_asserts_ = true;

      Handle<TurboshaftType> expected_type =
          type.AllocateOnHeap(Asm().isolate()->factory());

      CallBuiltin(Builtin::kCheckTurboshaftWord32Type, index, expected_type);
      std::cout << "Emitted runtime type check for " << index.id() << ":"
                << output_graph_.Get(index).ToString() << " (" << type << ")"
                << std::endl;
      emitting_asserts_ = false;
    } else if (kind == ConstantOp::Kind::kWord64) {
      DCHECK_EQ(emitting_asserts_, false);
      DCHECK(type.Is(Type::Word64()));

      Handle<TurboshaftType> expected_type =
          type.AllocateOnHeap(Asm().isolate()->factory());

      CallBuiltin(Builtin::kCheckTurboshaftWord64Type, index, expected_type);
      std::cout << "Emitted runtime type check for " << index.id() << ":"
                << output_graph_.Get(index).ToString() << " (" << type << ")"
                << std::endl;
      emitting_asserts_ = true;
    }
    return index;
  }

  template <typename T>
  void CallBuiltin(Builtin builtin, OpIndex actual_value_index,
                   Handle<T> expected_type) {
    Callable const callable = Builtins::CallableFor(
        Asm().isolate(), builtin);  // Builtin::kCheckTurboshaftWord32Type);
    const CallDescriptor* call_descriptor = Linkage::GetStubCallDescriptor(
        output_graph_.graph_zone(), callable.descriptor(),
        callable.descriptor().GetStackParameterCount(),
        CallDescriptor::kNoFlags, Operator::kNoThrow | Operator::kNoDeopt);

    OpIndex callee = Asm().HeapConstant(callable.code());
    base::SmallVector<OpIndex, 4> arguments;
    arguments.push_back(actual_value_index);
    arguments.push_back(Asm().HeapConstant(expected_type));
    arguments.push_back(Asm().Word32Constant(
        static_cast<uint32_t>(IntToSmi(actual_value_index.id()))));
    arguments.push_back(Asm().Word32Constant(NoContextConstant()));
    Asm().Call(callee, {arguments.data(), arguments.size()}, call_descriptor);
  }

 private:
  Graph& output_graph_;
  const GrowingSidetable<Type>& types_;
  bool emitting_asserts_ = false;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_
